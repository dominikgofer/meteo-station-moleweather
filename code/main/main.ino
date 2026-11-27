#include <Arduino.h>
#include <Preferences.h>
#include <esp_random.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <string.h>

#include "config.h"
#include "types.h"
#include "logger.h"
#include "sensors.h"
#include "sd_logger.h"
#include "web_server.h"

// Stan zachowywany w pamięci RTC między cyklami deep sleep
RTC_DATA_ATTR static uint32_t rtcBootCount = 0;
RTC_DATA_ATTR static uint32_t rtcSequenceNumber = 0;
RTC_DATA_ATTR static char rtcBootId[9] = {0};
RTC_DATA_ATTR static bool rtcNeedLongGpsWait = false;
RTC_DATA_ATTR static bool rtcLowBatteryLockout = false;

static Reading history[HISTORY_SIZE];
static size_t historyHead = 0;
static size_t historyCount = 0;
static uint32_t sequenceNumber = 0;

static bool power3V3On = false;
static bool power5VOn = false;
static bool wifiModeActive = false;
static bool powerOffRequested = false;
static uint32_t lastWifiSampleAt = 0;
static uint32_t lastBatteryCheckAt = 0;

static uint32_t sleepIntervalSec = SLEEP_INTERVAL_SEC;
static uint32_t wifiIntervalMs = WIFI_SAMPLE_INTERVAL_MS;

static void powerOn3V3() {
  if (power3V3On) return;
  digitalWrite(MOSFET_3V3_PIN, LOW);   // P-MOSFET: LOW = włączone
  power3V3On = true;
  delay(250);                          // stabilizacja zasilania karty SD i czujników 3.3V
  beginSensors3V3();
  beginSD();
}

static void powerOff3V3() {
  // Najpierw zamknij interfejsy i odłącz piny komunikacyjne (zero napięcia pasożytniczego)
  endSD();
  endSensors3V3();
  digitalWrite(MOSFET_3V3_PIN, HIGH);  // P-MOSFET: HIGH = wyłączone
  power3V3On = false;
}

static void powerOn5V() {
  if (power5VOn) return;
  digitalWrite(MOSFET_5V_PIN, HIGH);   // N-MOSFET -> P-MOSFET: HIGH = włączone
  power5VOn = true;
  delay(150);                          // stabilizacja przetwornicy Pololu 5V
  beginSensors5V();
}

static void powerOff5V() {
  // Najpierw zamknij Serial1 i odłącz piny 5V (PMS7003 + O3)
  endSensors5V();
  digitalWrite(MOSFET_5V_PIN, LOW);    // N-MOSFET: LOW = wyłączone
  power5VOn = false;
}

static void initControlPins() {
  // Zwolnij blokady pinów po wybudzeniu z deep sleep
  gpio_hold_dis(static_cast<gpio_num_t>(MOSFET_3V3_PIN));
  gpio_hold_dis(static_cast<gpio_num_t>(MOSFET_5V_PIN));
  gpio_hold_dis(static_cast<gpio_num_t>(BTN_LIGHT_PIN));
  rtc_gpio_deinit(static_cast<gpio_num_t>(BTN_INPUT_PIN));

  // Na starcie oba tory zasilania i podświetlenie wyłączone
  pinMode(MOSFET_3V3_PIN, OUTPUT);
  digitalWrite(MOSFET_3V3_PIN, HIGH);

  pinMode(MOSFET_5V_PIN, OUTPUT);
  digitalWrite(MOSFET_5V_PIN, LOW);

  pinMode(BTN_LIGHT_PIN, OUTPUT);
  digitalWrite(BTN_LIGHT_PIN, HIGH);

  pinMode(BTN_INPUT_PIN, INPUT_PULLUP);

  // Upewnij się, że wszystkie piny komunikacyjne są w stanie Hi-Z przed włączeniem zasilania
  endSD();
  endSensors3V3();
  endSensors5V();
}

static void waitForButtonRelease() {
  while (digitalRead(BTN_INPUT_PIN) == LOW) {
    delay(20);
  }
  delay(50);
}

static bool isBatteryCritical() {
  const float v = readBatteryVoltage();
  // Jeśli odczyt < 0.5 V (np. praca na USB bez baterii z otwartym dzielnikiem), nie blokuj płytki
  if (v < BATTERY_PRESENT_MIN_V) return false;

  if (rtcLowBatteryLockout) {
    if (v >= BATTERY_RECOVER_V) {
      rtcLowBatteryLockout = false;
      return false;
    }
    return true;
  }

  if (v <= BATTERY_CRITICAL_V) {
    rtcLowBatteryLockout = true;
    return true;
  }
  return false;
}

static void enterLowBatterySleep() {
  rtcLowBatteryLockout = true;
  stopAccessPoint();
  digitalWrite(BTN_LIGHT_PIN, HIGH);

  powerOff5V();
  powerOff3V3();
  waitForButtonRelease();

  gpio_hold_en(static_cast<gpio_num_t>(MOSFET_3V3_PIN));
  gpio_hold_en(static_cast<gpio_num_t>(MOSFET_5V_PIN));
  gpio_hold_en(static_cast<gpio_num_t>(BTN_LIGHT_PIN));

  // Wyłącz wszystkie źródła wybudzania (ZERO timera!)
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);

  // Zostawiamy tylko przycisk, aby po naładowaniu ogniwa > BATTERY_RECOVER_V dało się wybudzić stację.
  // Przypadkowe kliknięcie przy rozładowanej baterii uśpi stację z powrotem natychmiast w setup().
  rtc_gpio_init(static_cast<gpio_num_t>(BTN_INPUT_PIN));
  rtc_gpio_set_direction(static_cast<gpio_num_t>(BTN_INPUT_PIN), RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(static_cast<gpio_num_t>(BTN_INPUT_PIN));
  rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(BTN_INPUT_PIN));
  esp_deep_sleep_enable_gpio_wakeup(1ULL << BTN_INPUT_PIN, ESP_GPIO_WAKEUP_GPIO_LOW);

  esp_deep_sleep_start();
}

static void enterDeepSleep() {
  stopAccessPoint();
  digitalWrite(BTN_LIGHT_PIN, HIGH);

  powerOff5V();
  powerOff3V3();
  waitForButtonRelease();

  gpio_hold_en(static_cast<gpio_num_t>(MOSFET_3V3_PIN));
  gpio_hold_en(static_cast<gpio_num_t>(MOSFET_5V_PIN));
  gpio_hold_en(static_cast<gpio_num_t>(BTN_LIGHT_PIN));

  rtc_gpio_init(static_cast<gpio_num_t>(BTN_INPUT_PIN));
  rtc_gpio_set_direction(static_cast<gpio_num_t>(BTN_INPUT_PIN), RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(static_cast<gpio_num_t>(BTN_INPUT_PIN));
  rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(BTN_INPUT_PIN));

  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (sleepIntervalSec > 0) {
    esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(sleepIntervalSec) * 1000000ULL);
  }
  esp_deep_sleep_enable_gpio_wakeup(1ULL << BTN_INPUT_PIN, ESP_GPIO_WAKEUP_GPIO_LOW);

  esp_deep_sleep_start();
}

static void clearAllData() {
  clearSDData();
  historyCount = 0;
  historyHead = 0;
  sequenceNumber = 0;
  rtcSequenceNumber = 0;
  snprintf(rtcBootId, sizeof(rtcBootId), "%08lx", static_cast<unsigned long>(esp_random()));
  strncpy(bootId, rtcBootId, sizeof(bootId));
  debugPrint("All measurements cleared by user");
}

static void requestPowerOff() {
  powerOffRequested = true;
}

static void enterWifiMode() {
  // W trybie Wi-Fi szyna 5V MUSI być wyłączona, działa tylko 3.3V
  powerOff5V();
  powerOn3V3();

  loadHistoryFromSD(history, HISTORY_SIZE, historyCount, historyHead, sequenceNumber);
  rtcSequenceNumber = sequenceNumber;

  initWebServerData(history, &historyCount, &historyHead, &sequenceNumber);
  initWebServerSettings(&sleepIntervalSec, &wifiIntervalMs);
  initWebServerActions(clearAllData, requestPowerOff);
  digitalWrite(BTN_LIGHT_PIN, LOW);

  if (!startAccessPoint()) {
    debugPrint("Failed to start AP, returning to deep sleep");
    delay(200);
    enterDeepSleep();
  }

  waitForButtonRelease();
  lastWifiSampleAt = millis();
  lastBatteryCheckAt = millis();
  wifiModeActive = true;
}

static void storeAndLogReading(Reading &r) {
  r.id = ++sequenceNumber;
  rtcSequenceNumber = sequenceNumber;
  r.ms = uptimeMs();
  r.utc = readClockUTC(r.ms);

  history[historyHead] = r;
  historyHead = (historyHead + 1) % HISTORY_SIZE;
  if (historyCount < HISTORY_SIZE) historyCount++;

  saveReadingToSD(r);

  if (DEBUG_ENABLED) {
    debugPrint(
      "Sample #" + String(r.id) +
      " | air=" + String(r.v[AIR_TEMP], 1) +
      " C | PM2.5=" + String(r.v[PM25], 1) +
      " | O3=" + String(r.v[O3], 1) +
      " | NO2=" + String(r.v[NO2], 3)
    );
  }
}

static void takeWifiSample() {
  Reading r;
  readBME280(r);
  readProbe(r);
  readParticles(r);
  readOzone(r);
  readNO2(r);
  readGPS(r);
  storeAndLogReading(r);
}

// Zwraca true, jeśli przerwano czekanie przyciskiem Wi-Fi (lub niską baterią -> deep sleep)
static bool waitWithChecks(uint32_t waitStartMs, uint32_t maxDurationMs, bool poll5V, bool stopOnGpsFix) {
  uint32_t btnLowSince = 0;
  uint32_t lastBatMs = millis();

  while (static_cast<uint32_t>(millis() - waitStartMs) < maxDurationMs) {
    pollSensors(poll5V);

    if (stopOnGpsFix && hasGPSFix()) {
      debugPrint("GPS fix acquired early!");
      return false;
    }

    if (digitalRead(BTN_INPUT_PIN) == LOW) {
      if (btnLowSince == 0) btnLowSince = millis();
      if (static_cast<uint32_t>(millis() - btnLowSince) >= 40) {
        debugPrint("Button pressed during cycle -> switching to Wi-Fi mode");
        enterWifiMode();
        return true;
      }
    } else {
      btnLowSince = 0;
    }

    const uint32_t now = millis();
    if (static_cast<uint32_t>(now - lastBatMs) >= 1000) {
      lastBatMs = now;
      if (isBatteryCritical()) {
        enterLowBatterySleep();
        return true;
      }
    }

    delay(10);
  }
  return false;
}

static void runMeasurementCycle() {
  const uint32_t cycleStartMs = millis();

  // 1. Włącz 3.3V i NATYCHMIAST odczytaj BME280 zanim grzałki O3/NO2 podniosą temperaturę
  powerOn3V3();
  Reading r;
  readBME280(r);

  // 2. Włącz szynę 5V i rozgrzewaj czujniki przez WARMUP_5V_MS
  powerOn5V();
  const uint32_t warmupStartMs = millis();
  if (waitWithChecks(warmupStartMs, WARMUP_5V_MS, true, false)) {
    return; // przełączono do trybu Wi-Fi
  }

  // 3. Po rozgrzaniu pobierz dane z PMS, O3 i NO2, po czym od razu wyłącz prądożerne 5V
  readProbe(r);
  readParticles(r);
  readOzone(r);
  readNO2(r);
  powerOff5V();

  // 4. Przy pierwszym pomiarze po wyjściu z Wi-Fi daj GPS więcej czasu (do GPS_FIRST_FIX_TIMEOUT_MS)
  if (rtcNeedLongGpsWait) {
    if (!hasGPSFix()) {
      debugPrint("First measurement after Wi-Fi -> waiting for GPS fix...");
      if (waitWithChecks(cycleStartMs, GPS_FIRST_FIX_TIMEOUT_MS, false, true)) {
        return; // przełączono do trybu Wi-Fi
      }
    }
    rtcNeedLongGpsWait = false;
  }

  // 5. Odczytaj GPS, zapisz kompletny pomiar na SD i uśpij stację
  readGPS(r);
  storeAndLogReading(r);
  enterDeepSleep();
}

static void checkWifiStopButton() {
  static bool lastStablePressed = false;
  static uint32_t lastDebounceAt = 0;

  const bool rawPressed = (digitalRead(BTN_INPUT_PIN) == LOW);
  const uint32_t now = millis();

  if (rawPressed != lastStablePressed && (now - lastDebounceAt) >= 40) {
    lastDebounceAt = now;
    lastStablePressed = rawPressed;

    if (rawPressed) {
      debugPrint("Button pressed -> stopping Wi-Fi and going to deep sleep");
      rtcNeedLongGpsWait = true; // pierwszy pomiar po wyłączeniu Wi-Fi da GPS-owi więcej czasu
      enterDeepSleep();
    }
  }
}

void setup() {
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
  if (DEBUG_ENABLED && DEBUG_USB) {
    Serial.begin(115200);
    Serial.setTxTimeoutMs(0);
  }
#endif

  initControlPins();

  const esp_sleep_wakeup_cause_t wakeupCause = esp_sleep_get_wakeup_cause();
  const bool isReset = (wakeupCause == ESP_SLEEP_WAKEUP_UNDEFINED);

  if (isReset) {
    rtcBootCount = 0;
    rtcSequenceNumber = 0;
    rtcNeedLongGpsWait = false; // zmień na true, jeśli długi fix GPS ma być też po twardym resecie
    rtcLowBatteryLockout = false;
    snprintf(rtcBootId, sizeof(rtcBootId), "%08lx", static_cast<unsigned long>(esp_random()));
  }

  // Natychmiastowe sprawdzenie napięcia baterii zanim cokolwiek włączymy
  if (isBatteryCritical()) {
    enterLowBatterySleep();
    return;
  }

  // Wczytaj zapisane interwały z pamięci nieulotnej
  Preferences prefs;
  prefs.begin("meteo", true);
  sleepIntervalSec = prefs.getUInt("sleepSec", SLEEP_INTERVAL_SEC);
  wifiIntervalMs = prefs.getUInt("wifiMs", WIFI_SAMPLE_INTERVAL_MS);
  prefs.end();

  rtcBootCount++;
  strncpy(bootId, rtcBootId, sizeof(bootId));
  sequenceNumber = rtcSequenceNumber;

  debugPrint("Boot #" + String(rtcBootCount) + ", wakeup cause=" + String(static_cast<int>(wakeupCause)));

  // Wybudzenie przyciskiem (albo przycisk trzymany przy starcie) -> tryb Wi-Fi (tylko 3.3V)
  if (wakeupCause == ESP_SLEEP_WAKEUP_GPIO || digitalRead(BTN_INPUT_PIN) == LOW) {
    enterWifiMode();
    return;
  }

  // Jeśli stacja została wyłączona z poziomu interfejsu (interwał = 0), wraca od razu spać
  if (sleepIntervalSec == 0) {
    enterDeepSleep();
    return;
  }

  // Zwykły start lub wybudzenie timerem -> pełny pomiar (3.3V + 5V) i powrót do deep sleep
  runMeasurementCycle();
}

void loop() {
  // Pętla loop() wykonuje się tylko wtedy, gdy aktywny jest tryb Wi-Fi
  if (wifiModeActive) {
    if (powerOffRequested) {
      delay(300); // chwila na wysłanie odpowiedzi HTTP do telefonu
      enterDeepSleep();
      return;
    }

    const uint32_t now = millis();
    if (static_cast<uint32_t>(now - lastBatteryCheckAt) >= 5000) {
      lastBatteryCheckAt = now;
      if (isBatteryCritical()) {
        enterLowBatterySleep();
        return;
      }
    }

    pollSensors(false); // odbieranie danych z GPS (tylko szyna 3.3V)
    loopWebServer();
    checkWifiStopButton();

    if (static_cast<uint32_t>(now - lastWifiSampleAt) >= wifiIntervalMs) {
      lastWifiSampleAt = now;
      takeWifiSample();
    }

    delay(2);
  }
}