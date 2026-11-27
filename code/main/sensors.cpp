#include "sensors.h"
#include "config.h"
#include "logger.h"

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include "RTClib.h"
#include <PMS.h>
#include <TinyGPSPlus.h>
#include <driver/gpio.h>
#include <math.h>

static Adafruit_BME280 bme;
static RTC_DS3231 rtc;
static PMS pms(Serial1);
static PMS::DATA pmsData;
static TinyGPSPlus gps;

static bool bmeReady = false;
static bool rtcReady = false;
static bool pmsReady = false;
static bool pmsHasData = false;
static bool sensors3V3Active = false;
static bool sensors5VActive = false;

// Przestawia pin w stan wysokiej impedancji bez pull-up/pull-down (brak prądu pasożytniczego)
static void setPinSafeHiZ(int pin) {
  if (pin < 0) return;
  pinMode(pin, INPUT);
  gpio_pullup_dis(static_cast<gpio_num_t>(pin));
  gpio_pulldown_dis(static_cast<gpio_num_t>(pin));
}

// Oblicza przybliżone stężenie gazu utleniającego (Rs rośnie, napięcie spada)
// z wykorzystaniem stosunku Rs/R0 (rezystor RL skraca się we wzorze)
static float calcOxidizingGasPpm(float vSensor,
                                 float vcc,
                                 float v0CleanAir,
                                 float ppmAt2xR0,
                                 float curveExp,
                                 float maxPpm,
                                 float &outRatio) {
  const float vMin = 0.05f;
  const float vMax = vcc - 0.05f;

  const float vs = fmaxf(vMin, fminf(vSensor, vMax));
  const float v0 = fmaxf(vMin, fminf(v0CleanAir, vMax));

  // Rs/R0 = [v0 * (Vcc - vs)] / [vs * (Vcc - v0)]
  const float ratio = (v0 * (vcc - vs)) / (vs * (vcc - v0));
  outRatio = ratio;

  if (ratio <= GAS_RATIO_DEADBAND) {
    return 0.0f;
  }

  float ppm = ppmAt2xR0 * powf(ratio - 1.0f, curveExp);
  if (ppm < 0.0f) ppm = 0.0f;
  if (ppm > maxPpm) ppm = maxPpm;
  return ppm;
}

void readOzone(Reading &r) {
  if (!sensors5VActive) return;

  const int samples = 20;
  uint32_t sumMv = 0;
  for (int i = 0; i < samples; i++) {
    sumMv += analogReadMilliVolts(O3_PIN);
  }
  const float vPin = (sumMv / static_cast<float>(samples)) / 1000.0f;
  // Kompensacja dzielnika 1:1 (47k/47k) przed pinem ADC
  const float vSensor = vPin * O3_DIVIDER_RATIO;

  float ratio = 1.0f;
  r.v[O3] = calcOxidizingGasPpm(vSensor, O3_VCC, O3_V0_CLEAN_AIR,
                                O3_PPM_AT_2X_R0, O3_CURVE_EXP, O3_RANGE_PPM, ratio);

  debugPrint("O3 MQ131: pin=" + String(vPin, 3) + "V, sensor=" + String(vSensor, 3) +
             "V, Rs/R0=" + String(ratio, 2) + " -> " + String(r.v[O3], 2) + " ppm");
}

void readNO2(Reading &r) {
  if (!sensors3V3Active) return;

  const int samples = 20;
  uint32_t sumMv = 0;
  for (int i = 0; i < samples; i++) {
    sumMv += analogReadMilliVolts(NO2_PIN);
  }
  const float vPin = (sumMv / static_cast<float>(samples)) / 1000.0f;
  const float vSensor = vPin * NO2_DIVIDER_RATIO;

  float ratio = 1.0f;
  r.v[NO2] = calcOxidizingGasPpm(vSensor, NO2_VCC, NO2_V0_CLEAN_AIR,
                                 NO2_PPM_AT_2X_R0, NO2_CURVE_EXP, NO2_RANGE_PPM, ratio);

  debugPrint("NO2 SEN0574: sensor=" + String(vSensor, 3) +
             "V, Rs/R0=" + String(ratio, 2) + " -> " + String(r.v[NO2], 3) + " ppm");
}

void beginSensors3V3() {
  if (sensors3V3Active) return;

  analogReadResolution(12);
  analogSetPinAttenuation(NO2_PIN, ADC_11db);

  Wire.begin(I2C_SDA, I2C_SCL);

  bmeReady = bme.begin(0x76, &Wire);
  debugPrint(bmeReady ? "BME280 ready" : "BME280 unavailable");

  rtcReady = rtc.begin(&Wire);
  if (rtcReady) {
    if (FORCE_RTC_SYNC || rtc.lostPower()) {
      debugPrint("Setting RTC to compile time");
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    debugPrint("RTC DS3231 ready");
  } else {
    debugPrint("RTC DS3231 unavailable");
  }

  Serial0.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  debugPrint("GPS initialized on Serial0");

  sensors3V3Active = true;
}

void endSensors3V3() {
  if (sensors3V3Active) {
    Wire.end();
    Serial0.end();
    sensors3V3Active = false;
  }

  bmeReady = false;
  rtcReady = false;

  setPinSafeHiZ(I2C_SDA);
  setPinSafeHiZ(I2C_SCL);
  setPinSafeHiZ(GPS_RX_PIN);
  setPinSafeHiZ(GPS_TX_PIN);
  setPinSafeHiZ(NO2_PIN);
}

void beginSensors5V() {
  if (sensors5VActive) return;

  analogReadResolution(12);
  analogSetPinAttenuation(O3_PIN, ADC_11db);

  pmsHasData = false;
  Serial1.begin(9600, SERIAL_8N1, PMS_RX_PIN, PMS_TX_PIN);
  pmsReady = true;
  sensors5VActive = true;
  debugPrint("PMS7003 initialized on Serial1");
}

void endSensors5V() {
  if (sensors5VActive || pmsReady) {
    Serial1.end();
    pmsReady = false;
    sensors5VActive = false;
  }

  pmsHasData = false;

  setPinSafeHiZ(PMS_RX_PIN);
  setPinSafeHiZ(PMS_TX_PIN);
  setPinSafeHiZ(O3_PIN);
}

void pollSensors(bool poll5V) {
  if (poll5V && pmsReady) {
    while (Serial1.available() > 0) {
      if (pms.read(pmsData)) {
        pmsHasData = true;
      }
    }
  }

  if (sensors3V3Active) {
    while (Serial0.available() > 0) {
      gps.encode(Serial0.read());
    }
  }
}

bool hasGPSFix() {
  return gps.location.isValid() && gps.location.age() < 10000;
}

void readBME280(Reading &r) {
  if (bmeReady) {
    r.v[AIR_TEMP] = bme.readTemperature();
    r.v[HUMIDITY] = bme.readHumidity();
    r.v[PRESSURE] = bme.readPressure() / 100.0F;
  }
}

void readProbe(Reading &r) {
  (void)r;
}

void readParticles(Reading &r) {
  if (!pmsReady || !pmsHasData) return;

  r.v[PM1] = static_cast<float>(pmsData.PM_AE_UG_1_0);
  r.v[PM25] = static_cast<float>(pmsData.PM_AE_UG_2_5);
  r.v[PM10] = static_cast<float>(pmsData.PM_AE_UG_10_0);
}

void readGPS(Reading &r) {
  if (hasGPSFix()) {
    r.lat = gps.location.lat();
    r.lon = gps.location.lng();
    r.fix = true;
  } else {
    r.lat = NAN;
    r.lon = NAN;
    r.fix = false;
  }

  r.alt = gps.altitude.isValid() ? gps.altitude.meters() : NAN;
  r.sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
}

uint32_t readClockUTC(uint64_t ms) {
  (void)ms;
  return rtcReady ? rtc.now().unixtime() : 0;
}

bool getFormattedTimestamp(char *buffer, size_t len, uint64_t fallbackMs) {
  if (rtcReady) {
    DateTime now = rtc.now();
    snprintf(buffer, len, "%04d-%02d-%02d %02d:%02d:%02d",
             now.year(), now.month(), now.day(),
             now.hour(), now.minute(), now.second());
    return true;
  }
  snprintf(buffer, len, "Uptime_%llums", static_cast<unsigned long long>(fallbackMs));
  return false;
}

float readBMEAltitude() {
  return bmeReady ? bme.readAltitude(SEALEVELPRESSURE_HPA) : 0.0f;
}

float readBatteryVoltage() {
  analogReadResolution(12);
  analogSetPinAttenuation(BATTERY_PIN, ADC_11db);
  uint32_t sumMv = 0;
  for (int i = 0; i < 16; i++) {
    sumMv += analogReadMilliVolts(BATTERY_PIN);
  }
  // Dzielnik 1:1 na płytce FireBeetle 2 ESP32-C6 -> mnożymy przez 2
  return (sumMv / 16.0f) * 2.0f / 1000.0f;
}

int readBatteryPercent() {
  const float v = readBatteryVoltage();
  // Zakres Li-Po: BATTERY_CRITICAL_V (0%) -> 4.20 V (100%)
  int pct = static_cast<int>((v - BATTERY_CRITICAL_V) / (4.20f - BATTERY_CRITICAL_V) * 100.0f);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return pct;
}