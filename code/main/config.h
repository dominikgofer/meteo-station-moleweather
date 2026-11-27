#pragma once
#include <Arduino.h>

inline constexpr const char *AP_SSID = "ognistyzuczek";
inline constexpr const char *AP_PASSWORD = "123456789";

inline constexpr bool USE_MOCK_DATA = false;
inline constexpr bool DEBUG_ENABLED = true;
inline constexpr bool DEBUG_USB = false;
inline constexpr bool FORCE_RTC_SYNC = false;

// Czasy pracy w trybie oszczędzania energii (możesz zmniejszyć na czas testów)
inline constexpr uint32_t SLEEP_INTERVAL_SEC = 20;   // odstęp między pomiarami w sekundach
inline constexpr uint32_t WARMUP_5V_MS = 15000;       // czas rozruchu PMS7003 i MQ131 (15 s)
inline constexpr uint32_t SAMPLE_INTERVAL_MS = SLEEP_INTERVAL_SEC * 1000UL;
inline constexpr uint32_t WIFI_SAMPLE_INTERVAL_MS = 5000; // pomiar na żywo co 5 s w trybie Wi-Fi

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
inline constexpr int MOSFET_3V3_PIN = 7;    // P-MOSFET: LOW = włączone, HIGH = wyłączone
inline constexpr int MOSFET_5V_PIN = 6;    // N-MOSFET -> P-MOSFET: HIGH = włączone, LOW = wyłączone
inline constexpr int BTN_LIGHT_PIN = 8;     // HIGH = podświetlenie przycisku włączone
inline constexpr int BTN_INPUT_PIN = 3;     // LP GPIO 3, druga nóżka przycisku do GND

// Uwaga: na FireBeetle 2 ESP32-C6 LED_BUILTIN to GPIO 15 (zajęty przez MOSFET_5V_PIN),
// dlatego wyłączamy osobne sterowanie diodą błędów (-1).
inline constexpr int LED_PIN = -1;

inline constexpr float SEALEVELPRESSURE_HPA = 1013.25f;
inline constexpr const char *CSV_FILE_NAME = "/dane.csv";