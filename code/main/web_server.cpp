#include "web_server.h"
#include "config.h"
#include "logger.h"
#include "web_ui.h"
#include "sensors.h"

#include <SD.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <stdlib.h>

static WebServer server(80);
static bool apReady = false;

static const Reading *history = nullptr;
static const size_t *historyCount = nullptr;
static const size_t *historyHead = nullptr;
static const uint32_t *sequenceNumber = nullptr;

static uint32_t *sleepIntervalSecPtr = nullptr;
static uint32_t *wifiIntervalMsPtr = nullptr;

static void (*clearDataCallback)() = nullptr;
static void (*powerOffCallback)() = nullptr;

// Deklaracje wyprzedzające (forward declarations)
static void appendReadingJSON(String &out, const Reading &r);
static void handleData();
static void handleLogs();
static void handleSettings();
static void handleCsvDownload();
static void handleClearData();
static void handlePowerOff();

bool isAccessPointReady() {
  return apReady;
}

void initWebServerData(const Reading *historyBuf,
                       const size_t *countPtr,
                       const size_t *headPtr,
                       const uint32_t *seqPtr) {
  history = historyBuf;
  historyCount = countPtr;
  historyHead = headPtr;
  sequenceNumber = seqPtr;
}

void initWebServerSettings(uint32_t *sleepSecPtr, uint32_t *wifiMsPtr) {
  sleepIntervalSecPtr = sleepSecPtr;
  wifiIntervalMsPtr = wifiMsPtr;
}

void initWebServerActions(void (*clearFn)(), void (*powerOffFn)()) {
  clearDataCallback = clearFn;
  powerOffCallback = powerOffFn;
}

bool startAccessPoint() {
  if (apReady) {
    return true;
  }

  WiFi.mode(WIFI_AP);

  const IPAddress ip(192, 168, 4, 1);
  const IPAddress mask(255, 255, 255, 0);

  apReady = WiFi.softAPConfig(ip, ip, mask);
  if (apReady) {
    apReady = WiFi.softAP(AP_SSID, AP_PASSWORD, 6, false, 4);
  }

  if (!apReady) {
    debugPrint("Wi-Fi AP initialization failed");
    return false;
  }

  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on("/api/data", HTTP_GET, handleData);
  server.on("/api/logs", HTTP_GET, handleLogs);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/csv", HTTP_GET, handleCsvDownload);
  server.on("/api/clear", HTTP_POST, handleClearData);
  server.on("/api/poweroff", HTTP_POST, handlePowerOff);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  server.onNotFound([]() { server.send(404, "text/plain", "Page not found"); });

  server.begin();

  debugPrint("Wi-Fi network: " + String(AP_SSID));
  debugPrint("Open http://" + WiFi.softAPIP().toString());
  return true;
}

void loopWebServer() {
  if (apReady) {
    server.handleClient();
  }
}

void stopAccessPoint() {
  if (!apReady) {
    return;
  }

  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  apReady = false;
  debugPrint("Wi-Fi AP stopped");
}

static void appendReadingJSON(String &out, const Reading &r) {
  out += "{\"id\":";
  out += String(r.id);
  out += ",\"ms\":";
  out += uint64Text(r.ms);
  out += ",\"utc\":";
  out += String(r.utc);
  out += ",\"v\":[";

  for (size_t i = 0; i < METRIC_COUNT; i++) {
    if (i) out += ',';
    out += jsonNumber(r.v[i], 3);
  }

  out += "],\"lat\":";
  out += jsonNumber(r.lat, 6);
  out += ",\"lon\":";
  out += jsonNumber(r.lon, 6);
  out += ",\"alt\":";
  out += jsonNumber(r.alt, 1);
  out += ",\"fix\":";
  out += (r.fix ? "true" : "false");
  out += ",\"sats\":";
  out += String(static_cast<unsigned int>(r.sats));
  out += '}';
}

static void handleData() {
  uint32_t after = 0;

  if (server.arg("boot") == String(bootId)) {
    after = static_cast<uint32_t>(strtoul(server.arg("after").c_str(), nullptr, 10));
  }

  const uint32_t currentSeq = (sequenceNumber != nullptr) ? *sequenceNumber : 0;
  const size_t count = (historyCount != nullptr) ? *historyCount : 0;
  const size_t head = (historyHead != nullptr) ? *historyHead : 0;

  if (after > currentSeq) after = 0;

  const size_t oldest = (head + HISTORY_SIZE - count) % HISTORY_SIZE;
  size_t rowsToSend = 0;

  for (size_t i = 0; i < count; i++) {
    if (history[(oldest + i) % HISTORY_SIZE].id > after) rowsToSend++;
  }

  String out;
  if (!out.reserve(1024 + rowsToSend * 280)) {
    server.send(503, "text/plain", "Not enough memory");
    return;
  }

  const uint32_t currentSleepSec = (sleepIntervalSecPtr != nullptr) ? *sleepIntervalSecPtr : SLEEP_INTERVAL_SEC;
  const uint32_t currentWifiMs = (wifiIntervalMsPtr != nullptr) ? *wifiIntervalMsPtr : WIFI_SAMPLE_INTERVAL_MS;

  out += "{\"boot\":\"";
  out += bootId;
  out += "\",\"mock\":";
  out += (USE_MOCK_DATA ? "true" : "false");
  out += ",\"debug\":";
  out += (DEBUG_ENABLED ? "true" : "false");
  out += ",\"sampleMs\":";
  out += String(currentWifiMs);
  out += ",\"sleepSec\":";
  out += String(currentSleepSec);
  out += ",\"sleepMin\":";
  out += String(currentSleepSec / 60UL);
  out += ",\"wifiSec\":";
  out += String(currentWifiMs / 1000UL);
  out += ",\"capacity\":";
  out += String(static_cast<unsigned int>(HISTORY_SIZE));
  out += ",\"uptimeMs\":";
  out += uint64Text(uptimeMs());
  out += ",\"freeHeap\":";
  out += String(ESP.getFreeHeap());
  out += ",\"clients\":";
  out += String(WiFi.softAPgetStationNum());
  out += ",\"batV\":";
  out += jsonNumber(readBatteryVoltage(), 2);
  out += ",\"batPct\":";
  out += String(readBatteryPercent());
  out += ",\"rows\":[";

  bool first = true;
  for (size_t i = 0; i < count; i++) {
    const Reading &r = history[(oldest + i) % HISTORY_SIZE];
    if (r.id <= after) continue;

    if (!first) out += ',';
    first = false;

    appendReadingJSON(out, r);
  }

  out += "]}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", out);
}

static void handleLogs() {
  if (!DEBUG_ENABLED) {
    server.send(404, "text/plain", "Debug disabled");
    return;
  }

  String out = getDebugLogsText();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain; charset=utf-8", out.length() ? out : "Brak logow.\n");
}

static void handleSettings() {
  uint32_t newSleepSec = 0;

  if (server.hasArg("sleepMin")) {
    uint32_t newSleepMin = static_cast<uint32_t>(strtoul(server.arg("sleepMin").c_str(), nullptr, 10));
    if (newSleepMin > 0 && newSleepMin < 1) newSleepMin = 1;
    if (newSleepMin > 1440) newSleepMin = 1440;
    newSleepSec = newSleepMin * 60UL;
  } else if (server.hasArg("sleepSec")) {
    newSleepSec = static_cast<uint32_t>(strtoul(server.arg("sleepSec").c_str(), nullptr, 10));
    if (newSleepSec > 0 && newSleepSec < 60) newSleepSec = 60;
    if (newSleepSec > 86400) newSleepSec = 86400;
  } else {
    server.send(400, "text/plain", "Brak parametru sleepMin");
    return;
  }

  if (sleepIntervalSecPtr != nullptr) *sleepIntervalSecPtr = newSleepSec;

  Preferences prefs;
  prefs.begin("meteo", false);
  prefs.putUInt("sleepSec", newSleepSec);
  prefs.end();

  debugPrint("Sleep interval updated: " + String(newSleepSec / 60UL) + " min (" + String(newSleepSec) + " s)");

  String out = "{\"ok\":true,\"sleepSec\":" + String(newSleepSec) +
               ",\"sleepMin\":" + String(newSleepSec / 60UL) + "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", out);
}

static void handleCsvDownload() {
  if (!SD.exists(CSV_FILE_NAME)) {
    server.send(404, "text/plain", "Brak pliku dane.csv na karcie SD");
    return;
  }
  File file = SD.open(CSV_FILE_NAME, FILE_READ);
  if (!file) {
    server.send(500, "text/plain", "Nie mozna otworzyc pliku dane.csv");
    return;
  }
  server.sendHeader("Content-Disposition", "attachment; filename=\"dane.csv\"");
  server.sendHeader("Cache-Control", "no-store");
  server.streamFile(file, "text/csv");
  file.close();
}

static void handleClearData() {
  if (clearDataCallback != nullptr) {
    clearDataCallback();
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

static void handlePowerOff() {
  if (sleepIntervalSecPtr != nullptr) *sleepIntervalSecPtr = 0;

  Preferences prefs;
  prefs.begin("meteo", false);
  prefs.putUInt("sleepSec", 0);
  prefs.end();

  debugPrint("Power off requested from Web UI (infinite sleep)");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");

  if (powerOffCallback != nullptr) {
    powerOffCallback();
  }
}