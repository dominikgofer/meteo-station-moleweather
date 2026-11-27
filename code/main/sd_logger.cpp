#include "sd_logger.h"
#include "config.h"
#include "logger.h"
#include "sensors.h"

#include "FS.h"
#include "SD.h"
#include "SPI.h"
#include "RTClib.h"
#include <driver/gpio.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool sdReady = false;
static bool spiActive = false;

static void setPinSafeHiZ(int pin) {
  if (pin < 0) return;
  pinMode(pin, INPUT);
  gpio_pullup_dis(static_cast<gpio_num_t>(pin));
  gpio_pulldown_dis(static_cast<gpio_num_t>(pin));
}

bool beginSD() {
  if (sdReady) return true;

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  spiActive = true;

  const int maxAttempts = 5;
  for (int attempt = 1; attempt <= maxAttempts && !sdReady; attempt++) {
    sdReady = SD.begin(SD_CS, SPI, 1000000);
    if (!sdReady) {
      debugPrint("ERROR: Card Mount Failed (attempt " + String(attempt) + ")");
      delay(200);
    }
  }

  if (!sdReady) {
    return false;
  }

  debugPrint("SD card mounted successfully");

  if (!SD.exists(CSV_FILE_NAME)) {
    File file = SD.open(CSV_FILE_NAME, FILE_WRITE);
    if (file) {
      file.println("Data_Czas;Temperatura_C;Cisnienie_hPa;WysokoscBME_m;Wilgotnosc_%;PM1_0_ug3;PM2_5_ug3;PM10_0_ug3;O3_ppm;NO2_ppm;Szer_Geogr;Dlug_Geogr;Satelity;WysokoscGPS_m");
      file.close();
      debugPrint("Created new CSV file with headers");
    } else {
      debugPrint("ERROR: Failed to create CSV file");
    }
  }

  return true;
}

void endSD() {
  if (sdReady) {
    SD.end();
    sdReady = false;
  }
  if (spiActive) {
    SPI.end();
    spiActive = false;
  }

  setPinSafeHiZ(SD_CS);
  setPinSafeHiZ(SD_MOSI);
  setPinSafeHiZ(SD_MISO);
  setPinSafeHiZ(SD_SCK);
}

void saveReadingToSD(const Reading &r) {
  if (!sdReady) {
    debugPrint("ERROR: SD not ready, skipping save");
    return;
  }

  char timeBuffer[32];
  getFormattedTimestamp(timeBuffer, sizeof(timeBuffer), r.ms);

  const float temp = isfinite(r.v[AIR_TEMP]) ? r.v[AIR_TEMP] : 0.0f;
  const float press = isfinite(r.v[PRESSURE]) ? r.v[PRESSURE] : 0.0f;
  const float altBME = (isfinite(r.v[PRESSURE]) && r.v[PRESSURE] > 0.0f)
    ? (44330.0f * (1.0f - powf(r.v[PRESSURE] / SEALEVELPRESSURE_HPA, 0.1903f)))
    : 0.0f;
  const float hum = isfinite(r.v[HUMIDITY]) ? r.v[HUMIDITY] : 0.0f;
  const float no2 = isfinite(r.v[NO2]) ? r.v[NO2] : 0.0f;

  char o3Buf[16];
  if (isfinite(r.v[O3])) snprintf(o3Buf, sizeof(o3Buf), "%.2f", r.v[O3]);
  else                   snprintf(o3Buf, sizeof(o3Buf), "Brak");

  char pm1Buf[12], pm25Buf[12], pm10Buf[12];
  if (isfinite(r.v[PM1]))  snprintf(pm1Buf, sizeof(pm1Buf), "%d", static_cast<int>(r.v[PM1]));
  else                     snprintf(pm1Buf, sizeof(pm1Buf), "Brak");

  if (isfinite(r.v[PM25])) snprintf(pm25Buf, sizeof(pm25Buf), "%d", static_cast<int>(r.v[PM25]));
  else                     snprintf(pm25Buf, sizeof(pm25Buf), "Brak");

  if (isfinite(r.v[PM10])) snprintf(pm10Buf, sizeof(pm10Buf), "%d", static_cast<int>(r.v[PM10]));
  else                     snprintf(pm10Buf, sizeof(pm10Buf), "Brak");

  char latBuf[20], lonBuf[20], altGpsBuf[20];

  if (r.fix) {
    snprintf(latBuf, sizeof(latBuf), "%.6f", r.lat);
    snprintf(lonBuf, sizeof(lonBuf), "%.6f", r.lon);
  } else {
    snprintf(latBuf, sizeof(latBuf), "Brak_Fixu");
    snprintf(lonBuf, sizeof(lonBuf), "Brak_Fixu");
  }

  if (isfinite(r.alt)) {
    snprintf(altGpsBuf, sizeof(altGpsBuf), "%.2f", r.alt);
  } else {
    snprintf(altGpsBuf, sizeof(altGpsBuf), "Brak_Fixu");
  }

  char row[240];
  snprintf(row, sizeof(row),
           "%s;%.2f;%.2f;%.2f;%.2f;%s;%s;%s;%s;%.3f;%s;%s;%u;%s",
           timeBuffer, temp, press, altBME, hum,
           pm1Buf, pm25Buf, pm10Buf, o3Buf, no2,
           latBuf, lonBuf, static_cast<unsigned int>(r.sats),
           altGpsBuf);

  File file = SD.open(CSV_FILE_NAME, FILE_APPEND);
  if (file) {
    file.println(row);
    file.close();
  } else {
    debugPrint("ERROR: Failed to append to CSV file on SD");
  }
}

void loadHistoryFromSD(Reading *historyBuf,
                       size_t capacity,
                       size_t &count,
                       size_t &head,
                       uint32_t &seq) {
  count = 0;
  head = 0;
  if (!sdReady || historyBuf == nullptr || capacity == 0) return;

  File file = SD.open(CSV_FILE_NAME, FILE_READ);
  if (!file) {
    debugPrint("No CSV file to load history from");
    return;
  }

  // Pomiń nagłówek CSV
  if (file.available()) {
    file.readStringUntil('\n');
  }

  uint32_t rowId = 0;
  uint32_t firstUtc = 0;
  char line[256];

  while (file.available()) {
    size_t len = file.readBytesUntil('\n', line, sizeof(line) - 1);
    line[len] = '\0';
    while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == ' ')) {
      line[--len] = '\0';
    }
    if (len == 0) continue;

    // Podziel wiersz po znaku ';' na 14 kolumn
    char *cols[14];
    int colCount = 0;
    char *p = line;
    cols[colCount++] = p;
    while (*p != '\0' && colCount < 14) {
      if (*p == ';') {
        *p = '\0';
        cols[colCount++] = p + 1;
      }
      p++;
    }
    if (colCount < 14) continue;

    Reading r;
    r.id = ++rowId;

    int yr = 0, mo = 0, dy = 0, hr = 0, mi = 0, sc = 0;
    unsigned long long parsedMs = 0;
    if (sscanf(cols[0], "%d-%d-%d %d:%d:%d", &yr, &mo, &dy, &hr, &mi, &sc) == 6) {
      r.utc = DateTime(yr, mo, dy, hr, mi, sc).unixtime();
      if (firstUtc == 0) firstUtc = r.utc;
      r.ms = (r.utc >= firstUtc) ? static_cast<uint64_t>(r.utc - firstUtc) * 1000ULL : 0ULL;
    } else if (sscanf(cols[0], "Uptime_%llums", &parsedMs) == 1) {
      r.utc = 0;
      r.ms = static_cast<uint64_t>(parsedMs);
    } else {
      r.utc = 0;
      r.ms = static_cast<uint64_t>(rowId) * SAMPLE_INTERVAL_MS;
    }

    r.v[AIR_TEMP] = strtof(cols[1], nullptr);
    r.v[PRESSURE] = strtof(cols[2], nullptr);
    // cols[3] to WysokoscBME_m (nie ma osobnego pola w Reading)
    r.v[HUMIDITY] = strtof(cols[4], nullptr);
    r.v[PM1]  = (strncmp(cols[5], "Brak", 4) != 0) ? strtof(cols[5], nullptr) : NAN;
    r.v[PM25] = (strncmp(cols[6], "Brak", 4) != 0) ? strtof(cols[6], nullptr) : NAN;
    r.v[PM10] = (strncmp(cols[7], "Brak", 4) != 0) ? strtof(cols[7], nullptr) : NAN;
    r.v[O3] = (strncmp(cols[8], "Brak", 4) != 0) ? strtof(cols[8], nullptr) : NAN;
    r.v[NO2] = strtof(cols[9], nullptr);

    if (strncmp(cols[10], "Brak", 4) != 0 && strncmp(cols[11], "Brak", 4) != 0) {
      r.lat = strtod(cols[10], nullptr);
      r.lon = strtod(cols[11], nullptr);
      r.fix = true;
    } else {
      r.lat = NAN;
      r.lon = NAN;
      r.fix = false;
    }

    r.sats = static_cast<uint8_t>(strtoul(cols[12], nullptr, 10));
    r.alt = (strncmp(cols[13], "Brak", 4) != 0) ? strtof(cols[13], nullptr) : NAN;

    historyBuf[head] = r;
    head = (head + 1) % capacity;
    if (count < capacity) count++;
  }

  file.close();
  if (rowId > seq) seq = rowId;
  debugPrint("Loaded " + String(static_cast<unsigned int>(count)) + " samples from SD");
}

void clearSDData() {
  if (!sdReady) return;

  if (SD.exists(CSV_FILE_NAME)) {
    SD.remove(CSV_FILE_NAME);
  }

  File file = SD.open(CSV_FILE_NAME, FILE_WRITE);
  if (file) {
    file.println("Data_Czas;Temperatura_C;Cisnienie_hPa;WysokoscBME_m;Wilgotnosc_%;PM1_0_ug3;PM2_5_ug3;PM10_0_ug3;O3_ppm;NO2_ppm;Szer_Geogr;Dlug_Geogr;Satelity;WysokoscGPS_m");
    file.close();
    debugPrint("Cleared CSV file on reset");
  } else {
    debugPrint("ERROR: Failed to recreate CSV file");
  }
}