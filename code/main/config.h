#pragma once
#include <Arduino.h>

inline constexpr const char *AP_SSID = "ognistyzuczek";
inline constexpr const char *AP_PASSWORD = "123456789";

inline constexpr bool USE_MOCK_DATA = false;
inline constexpr bool DEBUG_ENABLED = true;
inline constexpr bool DEBUG_USB = false;
inline constexpr bool FORCE_RTC_SYNC = false;

// Czasy pracy w trybie oszczędzania energii
inline constexpr uint32_t SLEEP_INTERVAL_MIN = 15; // domyślny odstęp między pomiarami w minutach
inline constexpr uint32_t SLEEP_INTERVAL_SEC = SLEEP_INTERVAL_MIN * 60UL;
inline constexpr uint32_t WARMUP_5V_MS = 30000;            // czas rozgrzewania PMS7003, O3 i NO2 [ms]
inline constexpr uint32_t GPS_FIRST_FIX_TIMEOUT_MS = 60000; // maks. czas na 1. fix GPS po wyjściu z Wi-Fi [ms]
inline constexpr uint32_t SAMPLE_INTERVAL_MS = SLEEP_INTERVAL_SEC * 1000UL;
inline constexpr uint32_t WIFI_SAMPLE_INTERVAL_MS = 5000;   // pomiar na żywo co 5 s w trybie Wi-Fi

// Zabezpieczenie ogniwa Li-Po
inline constexpr float BATTERY_CRITICAL_V = 3.25f;    // natychmiastowe uśpienie (zakres 3.2 - 3.3 V)
inline constexpr float BATTERY_RECOVER_V  = 3.45f;    // napięcie powrotu po ładowaniu (histereza)
inline constexpr float BATTERY_PRESENT_MIN_V = 0.50f; // poniżej 0.5 V brak ogniwa / test na samym USB

// --- Kalibracja metalowego MQ131 (wersja High Concentration: 10–1000 ppm O3) ---
// Zasilany z 5V, na wejściu ADC dzielnik 1:1 (napięcie na pinie * 2)
inline constexpr float O3_VCC           = 5.0f;
inline constexpr float O3_DIVIDER_RATIO = 2.0f;
inline constexpr float O3_V0_CLEAN_AIR  = 1.31f;  // <-- Wpisz tu zmierzone V_sensor w czystym powietrzu!
inline constexpr float O3_RANGE_PPM     = 1000.0f;
// Z noty Winsen MQ131-H: Rs(200 ppm) / R0 >= 2.0
inline constexpr float O3_PPM_AT_2X_R0  = 200.0f;
inline constexpr float O3_CURVE_EXP     = 1.50f;

// --- Kalibracja DFRobot SEN0574 (MEMS GM-102B: 0.1–10 ppm NO2) ---
// Zasilany z szyny 3.3V bez dzielnika
inline constexpr float NO2_VCC           = 3.3f;
inline constexpr float NO2_DIVIDER_RATIO = 1.0f;
inline constexpr float NO2_V0_CLEAN_AIR  = 2.55f; // <-- Wpisz tu zmierzone V_sensor w czystym powietrzu!
inline constexpr float NO2_RANGE_PPM     = 10.0f;
// Z noty DFRobot SEN0574 / GM-102B: R0 / Rs(2..5 ppm) <= 0.5 -> Rs/R0 >= 2.0
inline constexpr float NO2_PPM_AT_2X_R0  = 3.0f;
inline constexpr float NO2_CURVE_EXP     = 1.30f;

// Strefa martwa szumu ADC wokół czystego powietrza (Rs/R0 <= 1.02 -> 0 ppm)
inline constexpr float GAS_RATIO_DEADBAND = 1.02f;

inline constexpr size_t HISTORY_SIZE = 120;

inline constexpr size_t LOG_LINES = 32;
inline constexpr size_t LOG_LINE_LENGTH = 160;

// Piny SD (SPI) — zasilane z szyny 3.3V (MOSFET_3V3_PIN)
inline constexpr int SD_CS = 18;
inline constexpr int SD_MOSI = 22;
inline constexpr int SD_MISO = 23;
inline constexpr int SD_SCK = 21;

// Piny I2C (BME280, RTC DS3231) — zasilane z szyny 3.3V
inline constexpr int I2C_SDA = 19;
inline constexpr int I2C_SCL = 20;

// Piny PMS7003 (Serial1, szyna 5V) i GPS (Serial0, szyna 3.3V)
inline constexpr int PMS_RX_PIN = 5;
inline constexpr int PMS_TX_PIN = 4;
inline constexpr int GPS_RX_PIN = 17;
inline constexpr int GPS_TX_PIN = 16;
inline constexpr int BATTERY_PIN = 0; // Fabryczny dzielnik napięcia baterii na FireBeetle 2 ESP32-C6

// Piny analogowe (O3 na szynie 5V przez dzielnik, NO2 na szynie 3.3V)
inline constexpr int O3_PIN = 1;
inline constexpr int NO2_PIN = 2;

// Sterowanie zasilaniem MOSFET, podświetleniem i przyciskiem Wi-Fi
inline constexpr int MOSFET_3V3_PIN = 7; // P-MOSFET: LOW = włączone, HIGH = wyłączone
inline constexpr int MOSFET_5V_PIN = 6;  // N-MOSFET -> P-MOSFET: HIGH = włączone, LOW = wyłączone
inline constexpr int BTN_LIGHT_PIN = 8;  // LOW = podświetlenie włączone, HIGH = wyłączone
inline constexpr int BTN_INPUT_PIN = 3;  // LP GPIO 3, druga nóżka przycisku do GND

inline constexpr int LED_PIN = -1;

inline constexpr float SEALEVELPRESSURE_HPA = 1013.25f;
inline constexpr const char *CSV_FILE_NAME = "/dane.csv";