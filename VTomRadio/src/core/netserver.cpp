// clang-format off
#include "options.h"
#include "Arduino.h"
#include <LittleFS.h>
#include <Update.h>
#include "config.h"
#include "netserver.h"
#ifdef USE_BLUETOOTH
#include "bluetooth.h"
#endif
#include "player.h"
#include "display.h"
#include "network.h"
#include "mqtt.h"
#include "controls.h"
#include "commandhandler.h"
#include "timekeeper.h"
#include "fs_api_http.h"
#include "../displays/widgets/widgetsconfig.h"
#include "../displays/lgfx/screen_capture.h"

#ifdef USE_DLNA  //DLNA mod
  #include "../dlna/dlna_index.h"
  #include "../dlna/dlna_service.h"
  #include "../dlna/dlna_settings.h"
#endif

#if DSP_MODEL == DSP_DUMMY
  #define DUMMYDISPLAY
#endif

#ifdef USE_SD
  #include "sdmanager.h"
#endif
#ifndef MIN_MALLOC
  #define MIN_MALLOC 24112
#endif
#ifndef NSQ_SEND_DELAY
  //#define NSQ_SEND_DELAY       portMAX_DELAY
  #define NSQ_SEND_DELAY pdMS_TO_TICKS(300)
#endif
#ifndef NS_QUEUE_TICKS
  //#define NS_QUEUE_TICKS pdMS_TO_TICKS(2)
  #define NS_QUEUE_TICKS 0
#endif

#ifdef DEBUG_V
  #define DBGVB(...)             \
    {                            \
      char buf[200];             \
      sprintf(buf, __VA_ARGS__); \
      Serial.print("[DEBUG]\t"); \
      Serial.println(buf);       \
    }
#else
  #define DBGVB(...)
#endif

//#define CORS_DEBUG //Enable CORS policy: 'Access-Control-Allow-Origin' (for testing)

NetServer netserver;

AsyncWebServer webserver(80);
AsyncWebSocket websocket("/ws");

void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final);
void handleIndex(AsyncWebServerRequest *request);
void handleNotFound(AsyncWebServerRequest *request);
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);

bool shouldReboot = false;

static String   g_wifiScanCache = "[]";
static uint32_t g_wifiScanCacheMs = 0;
static bool     g_wifiScanRunning = false;
static uint32_t g_wifiScanStartMs = 0;
static constexpr uint32_t WIFI_SCAN_CACHE_TTL_MS = 15000;
static constexpr uint32_t WIFI_SCAN_MAX_WAIT_MS = 15000;
static bool     g_webboardUploadHadError = false;

#if IR_PIN != 255
static bool parseIrCodeToken(const String &token, uint64_t &outValue) {
  String normalized = token;
  normalized.trim();
  if (!normalized.length()) {
    outValue = 0;
    return true;
  }

  char *end = nullptr;
  unsigned long long parsed = strtoull(normalized.c_str(), &end, 0);
  if (end == normalized.c_str()) {
    return false;
  }
  while (*end == ' ') {
    ++end;
  }
  if (*end != '\0') {
    return false;
  }
  outValue = static_cast<uint64_t>(parsed);
  return true;
}

static int splitSimpleCsvLine(const String &line, String tokens[], int maxTokens) {
  int tokenCount = 0;
  int start = 0;
  for (int i = 0; i <= static_cast<int>(line.length()) && tokenCount < maxTokens; i++) {
    bool isDelimiter = (i == static_cast<int>(line.length())) || line[i] == ',' || line[i] == ';' || line[i] == '\t';
    if (!isDelimiter) {
      continue;
    }
    tokens[tokenCount] = line.substring(start, i);
    tokens[tokenCount].trim();
    tokenCount++;
    start = i + 1;
  }
  return tokenCount;
}

static String buildIrCodesCsv() {
  String out;
  out.reserve(900);
  out += "button,bank0,bank1,bank2\n";
  char valBuf[32];
  for (int btn = 0; btn < IR_BUTTON_COUNT; btn++) {
    out += String(btn);
    for (int bank = 0; bank < 3; bank++) {
      snprintf(valBuf, sizeof(valBuf), ",0x%llX", config.ircodes.irVals[btn][bank]);
      out += valBuf;
    }
    out += "\n";
  }
  return out;
}

static bool importIrCodesCsv(const String &csv, String &error) {
  ircodes_t imported = config.ircodes;
  bool anyImported = false;
  int pos = 0;

  while (pos <= static_cast<int>(csv.length())) {
    int lineEnd = csv.indexOf('\n', pos);
    if (lineEnd < 0) {
      lineEnd = csv.length();
    }

    String line = csv.substring(pos, lineEnd);
    line.trim();
    pos = lineEnd + 1;

    if (!line.length()) {
      continue;
    }

    String cols[4];
    int colCount = splitSimpleCsvLine(line, cols, 4);
    if (colCount < 4) {
      if (!anyImported && (line.startsWith("button") || line.startsWith("Button"))) {
        continue;
      }
      error = "invalid csv row";
      return false;
    }

    char *btnEnd = nullptr;
    long btnIdx = strtol(cols[0].c_str(), &btnEnd, 10);
    if (btnEnd == cols[0].c_str() || *btnEnd != '\0') {
      if (!anyImported && (cols[0].startsWith("button") || cols[0].startsWith("Button"))) {
        continue;
      }
      error = "invalid button index";
      return false;
    }
    if (btnIdx < 0 || btnIdx >= IR_BUTTON_COUNT) {
      error = "button index out of range";
      return false;
    }

    for (int bank = 0; bank < 3; bank++) {
      uint64_t parsed = 0;
      if (!parseIrCodeToken(cols[bank + 1], parsed)) {
        error = "invalid IR value";
        return false;
      }
      // Repeat sentinel codes are not valid standalone mappings in runtime.
      if (parsed == UINT64_MAX || parsed == 0xFFFFFFFFULL) {
        parsed = 0;
      }
      imported.irVals[btnIdx][bank] = parsed;
    }

    anyImported = true;
  }

  if (!anyImported) {
    error = "no IR rows found";
    return false;
  }

  if (!config.saveIR(imported)) {
    error = "failed to save IR codes";
    return false;
  }
  config.ircodes = imported;
  netserver.irValsToWs();
  return true;
}
#endif

static bool isEmptyFsKnownPath(const String &url) {
  return url == "/" || url == "/webboard" || url == "/variables.js" || url == "/wifiscan" || url == "/favicon.ico" || url == "/emergency";
}

static bool isCaptivePortalProbePath(const String &url) {
  return url == "/generate_204" || url == "/gen_204" || url == "/hotspot-detect.html" || url == "/library/test/success.html"
         || url == "/connecttest.txt" || url == "/ncsi.txt" || url == "/success.txt" || url == "/fwlink";
}

static bool shouldRedirectEmptyFsRequest(AsyncWebServerRequest *request) {
  if (!config.emptyFS || request->method() != HTTP_GET) {
    return false;
  }

  const String &url = request->url();
  if (isEmptyFsKnownPath(url)) {
    return false;
  }

  if (isCaptivePortalProbePath(url)) {
    return true;
  }

  const String &host = request->host();
  if (!host.length()) {
    return false;
  }

  const String apHost = WiFi.softAPIP().toString();
  return host != apHost && host != (apHost + ":80");
}

static bool hasRequiredWebboardFiles() {
  const char *requiredWebFiles[] = {
    "dragpl.js", "ir.css", "irrecord.html", "ir.js", "logo.svg", "options.html", "player.html", "script.js", "style.css", "updform.html", "theme.css", "theme-editor.html", "volcurve.html", "wifiset.html"
#ifdef USE_BLUETOOTH
    , "bt.html"
#endif
  };
  const char *requiredFonts[] = {
    "roboto9.vlw", "roboto12.vlw", "roboto16.vlw", "roboto18.vlw", "roboto20.vlw", "roboto22.vlw", "roboto24.vlw", "roboto26.vlw", "roboto36.vlw"
  };

  bool ok = true;
  for (size_t i = 0; i < sizeof(requiredWebFiles) / sizeof(requiredWebFiles[0]); i++) {
    String plainPath = String("/www/") + requiredWebFiles[i];
    String gzPath = plainPath + ".gz";
    if (!LittleFS.exists(plainPath) && !LittleFS.exists(gzPath)) {
      Serial.printf("[WEBBOARD] Missing required www file: %s\n", requiredWebFiles[i]);
      ok = false;
    }
  }

  for (size_t i = 0; i < sizeof(requiredFonts) / sizeof(requiredFonts[0]); i++) {
    String fontPath = String("/fonts/") + requiredFonts[i];
    if (!LittleFS.exists(fontPath)) {
      Serial.printf("[WEBBOARD] Missing required font file: %s\n", requiredFonts[i]);
      ok = false;
    }
  }

  return ok;
}

static void finalizeWifiScanCache(int n) {
  struct ScanItem {
    String ssid;
    int32_t rssi;
  };

  auto jsonEscape = [](String s) {
    s.replace("\\", "\\\\");
    s.replace("\"", "\\\"");
    return s;
  };

  if (n <= 0) {
    g_wifiScanCache = "[]";
    g_wifiScanCacheMs = millis();
    WiFi.scanDelete();
    return;
  }

  const int maxItems = 40;
  if (n > maxItems) {
    n = maxItems;
  }

  ScanItem items[maxItems];
  int count = 0;

  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (!ssid.length()) {
      continue;
    }

    int existing = -1;
    for (int j = 0; j < count; j++) {
      if (items[j].ssid == ssid) {
        existing = j;
        break;
      }
    }

    int32_t rssi = WiFi.RSSI(i);
    if (existing >= 0) {
      if (rssi > items[existing].rssi) {
        items[existing].rssi = rssi;
      }
    } else {
      items[count].ssid = ssid;
      items[count].rssi = rssi;
      count++;
    }
  }

  for (int i = 0; i < count - 1; i++) {
    for (int j = i + 1; j < count; j++) {
      if (items[j].rssi > items[i].rssi) {
        ScanItem tmp = items[i];
        items[i] = items[j];
        items[j] = tmp;
      }
    }
  }

  String out = "[";
  for (int i = 0; i < count; i++) {
    if (i) {
      out += ",";
    }
    out += "{\"ssid\":\"" + jsonEscape(items[i].ssid) + "\",\"rssi\":" + String(items[i].rssi) + "}";
  }
  out += "]";

  g_wifiScanCache = out;
  g_wifiScanCacheMs = millis();
  WiFi.scanDelete();
}

static void updateWifiScanCache() {
  if (!g_wifiScanRunning) {
    return;
  }

  int scanState = WiFi.scanComplete();

  if (scanState == WIFI_SCAN_RUNNING) {
    if (millis() - g_wifiScanStartMs > WIFI_SCAN_MAX_WAIT_MS) {
      WiFi.scanDelete();
      g_wifiScanRunning = false;
      g_wifiScanStartMs = 0;
    }
    return;
  }

  g_wifiScanRunning = false;
  g_wifiScanStartMs = 0;

  if (scanState == WIFI_SCAN_FAILED) {
    WiFi.scanDelete();
    return;
  }

  finalizeWifiScanCache(scanState);
}

static void startWifiScanIfNeeded() {
  updateWifiScanCache();
  if (g_wifiScanRunning) {
    return;
  }

  bool cacheFresh = g_wifiScanCacheMs != 0 && (millis() - g_wifiScanCacheMs < WIFI_SCAN_CACHE_TTL_MS);
  if (cacheFresh) {
    return;
  }

  int rc = WiFi.scanNetworks(true, true);
  if (rc == WIFI_SCAN_RUNNING) {
    g_wifiScanRunning = true;
    g_wifiScanStartMs = millis();
  } else if (rc >= 0) {
    finalizeWifiScanCache(rc);
  }
}
#ifdef MQTT_ROOT_TOPIC
//Ticker mqttplaylistticker;
bool mqttplaylistblock = false;
void mqttplaylistSend() {
  mqttplaylistblock = true;
  //  mqttplaylistticker.detach();
  mqttPublishPlaylist();
  mqttplaylistblock = false;
}
#endif

char *updateError() {
  sprintf(netserver.nsBuf, "Update failed with error (%d)<br /> %s", (int)Update.getError(), Update.errorString());
  return netserver.nsBuf;
}

bool NetServer::begin(bool quiet) {
  if (network.status == SDREADY) {
    return true;
  }
  if (!quiet) {
    Serial.print("##[BOOT]#\tnetserver.begin\t");
  }
  importRequest = IMDONE;
  irRecordEnable = false;
  playerBufMax = psramInit() ? 300000 : 1600 * config.store.abuff;
  nsQueue = xQueueCreate(20, sizeof(nsRequestParams_t));
  while (nsQueue == NULL) {
    ;
  }

  webserver.on("/", HTTP_ANY, handleIndex);
  fs_api_http::register_routes(webserver);
  webserver.onNotFound(handleNotFound);
  webserver.onFileUpload(handleUpload);
//DLNA mod
#ifdef USE_DLNA

  /* ================= DLNA INIT ================= */
  webserver.on("/dlna/init", HTTP_GET, [](AsyncWebServerRequest *request) {
    //DLNA modplus

    if (dlna_isBusy()) {
      request->send(429, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }

    config.resumeAfterModeChange = player.isRunning();
    if (config.resumeAfterModeChange) {
      player.sendCommand({PR_STOP, 0});
    }
    //DLNA modplus
    DlnaJob j{};
    j.type = DJ_INIT;
    j.reqId = dlna_next_reqId();

    dlna_status_setBusy(j, "queued");
    if (!dlna_worker_enqueue(j)) {
      dlna_status_setDone(j, false, 503, "queue full");
      request->send(503, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }

    request->send(202, "application/json", "{\"queued\":true}");
  });

  /* ================= DLNA SERVER SETTINGS ================= */
  webserver.on("/dlna/getserver", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *r = request->beginResponse(200, "application/json", dlnaSettingsJson());
    r->addHeader("Cache-Control", "no-store");
    request->send(r);
  });

  webserver.on("/dlna/setserver", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (dlna_isBusy()) {
      request->send(429, "application/json", "{\"ok\":false,\"error\":\"DLNA worker busy\"}");
      return;
    }

    const String host = request->hasParam("host") ? request->getParam("host")->value() : String();
    const String port = request->hasParam("port") ? request->getParam("port")->value() : String();
    const String root = request->hasParam("root") ? request->getParam("root")->value() : String();

    const DlnaSettings before = dlnaSettingsGet();
    const char *err = nullptr;
    if (!dlnaSettingsSave(host, port.toInt(), root, err)) {
      request->send(400, "application/json", String("{\"ok\":false,\"error\":\"") + err + "\"}");
      return;
    }

    // A control URL csak szerverváltásnál érvénytelen; a gyökérmappa módosítása nem igényel újrakeresést
    const DlnaSettings after = dlnaSettingsGet();
    if (strcmp(before.host, after.host) != 0 || before.port != after.port) dlnaClearControlUrl();
    request->send(200, "application/json", String("{\"ok\":true,\"settings\":") + dlnaSettingsJson() + "}");
  });

  /* ================= DLNA SERVER DISCOVERY ================= */
  webserver.on("/dlna/discover", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (dlna_isBusy()) {
      request->send(429, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }

    DlnaJob j{};
    j.type = DJ_DISCOVER;
    j.reqId = dlna_next_reqId();

    dlna_status_setBusy(j, "queued");
    if (!dlna_worker_enqueue(j)) {
      dlna_status_setDone(j, false, 503, "queue full");
      request->send(503, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }
    request->send(202, "application/json", String("{\"queued\":true,\"reqId\":") + j.reqId + "}");
  });

  webserver.on("/dlna/servers", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *r = request->beginResponse(200, "application/json", dlna_servers_json());
    r->addHeader("Cache-Control", "no-store");
    request->send(r);
  });

  /* ================= DLNA LIST ================= */
  webserver.on("/dlna/list", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("objectId")) {
      request->send(400, "application/json", "{\"ok\":false,\"error\":\"Missing objectId\"}");
      return;
    }

    if (!dlnaGetControlUrl().length()) {
      request->send(503, "application/json", "{\"ok\":false,\"error\":\"DLNA not initialized\"}");
      return;
    }

    if (dlna_isBusy()) {
      request->send(429, "application/json", "{\"ok\":false,\"error\":\"DLNA worker busy\"}");
      return;
    }

    String objectId = request->getParam("objectId")->value();
    uint32_t start = request->hasParam("start") ? request->getParam("start")->value().toInt() : 0;
    uint32_t reqId = dlna_next_reqId();

    // A böngészés a worker taskban fut; az eredményt a /dlna/listresult adja
    if (!dlna_list_submit(objectId.c_str(), start, reqId)) {
      request->send(429, "application/json", "{\"ok\":false,\"error\":\"DLNA list busy\"}");
      return;
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "{\"queued\":true,\"reqId\":%u}", (unsigned)reqId);
    request->send(202, "application/json", buf);
  });

  /* ================= DLNA LIST RESULT ================= */
  webserver.on("/dlna/listresult", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("reqId")) {
      request->send(400, "application/json", "{\"ok\":false,\"error\":\"Missing reqId\"}");
      return;
    }

    uint32_t reqId = request->getParam("reqId")->value().toInt();
    String json;
    int rc = dlna_list_result(reqId, json);

    if (rc == 0) {
      request->send(202, "application/json", "{\"pending\":true}");
      return;
    }
    if (rc < 0) {
      request->send(rc == -2 ? 404 : 500, "application/json", "{\"ok\":false,\"error\":\"Browse failed\"}");
      return;
    }

    AsyncWebServerResponse *r = request->beginResponse(200, "application/json", json);
    r->addHeader("Cache-Control", "no-store");
    request->send(r);
  });

  /* ================= DLNA BUILD ================= */
  webserver.on("/dlna/build", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("objectId")) {
      request->send(400, "text/plain", "Missing objectId");
      return;
    }

    String oid = request->getParam("objectId")->value();
    Serial.printf("[DLNA][HTTP] %s objectId='%s'\n", "/dlna/build", oid.c_str());

    if (dlna_isBusy()) {
      request->send(429, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }

    DlnaJob j{};
    j.type = DJ_BUILD;
    strlcpy(j.objectId, request->getParam("objectId")->value().c_str(), sizeof(j.objectId));
    j.reqId = dlna_next_reqId();
    j.hardLimit = request->hasParam("limit") ? request->getParam("limit")->value().toInt() : 20000;
    j.start = request->hasParam("scanStart") ? request->getParam("scanStart")->value().toInt() : 0;

    dlna_status_setBusy(j, "queued");
    if (!dlna_worker_enqueue(j)) {
      dlna_status_setDone(j, false, 503, "queue full");
      request->send(503, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }
    request->send(202, "application/json", String("{\"queued\":true,\"reqId\":") + j.reqId + "}");
  });

  /* ================= DLNA APPEND ================= */
  webserver.on("/dlna/append", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("objectId")) {
      request->send(400, "text/plain", "Missing objectId");
      return;
    }

    String oid = request->getParam("objectId")->value();
    Serial.printf("[DLNA][HTTP] %s objectId='%s'\n", "/dlna/append", oid.c_str());

    if (dlna_isBusy()) {
      request->send(429, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }

    DlnaJob j{};
    j.type = DJ_APPEND;
    strlcpy(j.objectId, request->getParam("objectId")->value().c_str(), sizeof(j.objectId));
    j.reqId = dlna_next_reqId();
    j.hardLimit = request->hasParam("limit") ? request->getParam("limit")->value().toInt() : 20000;
    j.start = request->hasParam("scanStart") ? request->getParam("scanStart")->value().toInt() : 0;

    dlna_status_setBusy(j, "queued");
    if (!dlna_worker_enqueue(j)) {
      dlna_status_setDone(j, false, 503, "queue full");
      request->send(503, "application/json", "{\"queued\":false,\"busy\":true}");
      return;
    }
    request->send(202, "application/json", String("{\"queued\":true,\"reqId\":") + j.reqId + "}");
  });

  /* ================= DLNA SELECTED TRACKS (build/append) ================= */
  webserver.on(
    "/dlna/sel", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      const String mode = request->hasParam("mode") ? request->getParam("mode")->value() : String("");
      if (mode != "build" && mode != "append") {
        request->send(400, "application/json", "{\"queued\":false,\"error\":\"bad mode\"}");
        return;
      }
      if (dlna_isBusy()) {
        request->send(429, "application/json", "{\"queued\":false,\"busy\":true}");
        return;
      }
      if (dlna_sel_overflow()) {
        request->send(413, "application/json", "{\"queued\":false,\"error\":\"selection too large\"}");
        return;
      }
      if (dlna_sel_empty()) {
        request->send(400, "application/json", "{\"queued\":false,\"error\":\"empty selection\"}");
        return;
      }

      DlnaJob j{};
      j.type = (mode == "append") ? DJ_APPEND_SEL : DJ_BUILD_SEL;
      j.reqId = dlna_next_reqId();

      dlna_status_setBusy(j, "queued");
      if (!dlna_worker_enqueue(j)) {
        dlna_status_setDone(j, false, 503, "queue full");
        request->send(503, "application/json", "{\"queued\":false,\"busy\":true}");
        return;
      }
      request->send(202, "application/json", String("{\"queued\":true,\"reqId\":") + j.reqId + "}");
    },
    nullptr,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      // Foglalt worker mellett nem írjuk át a függőben lévő kijelölést
      if (dlna_isBusy()) return;
      dlna_sel_chunk(data, len, index);
    }
  );

  /* ================= DLNA CLEAR (DLNA lista törlése) ================= */
  webserver.on("/dlna/clear", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (dlna_isBusy()) {
      request->send(429, "application/json", "{\"ok\":false,\"busy\":true}");
      return;
    }

    if (config.store.playlistSource == PL_SRC_DLNA) {
      // Az aktív lista törlése előtt visszaváltunk a web rádió listára
      if (player.isRunning()) {
        player.sendCommand({PR_STOP, 0});
      }
      config.store.playlistSource = PL_SRC_WEB;
      config.saveValue(&config.store.playlistSource, (uint8_t)PL_SRC_WEB);
      config.loadStation(config.lastStation());
      if (player_on_station_change) {
        player_on_station_change();
      }
    }

    xSemaphoreTake(g_littlefsMux, portMAX_DELAY);
    LittleFS.remove(PLAYLIST_DLNA_PATH);
    LittleFS.remove(INDEX_DLNA_PATH);
    LittleFS.remove(TMP_PATH);
    xSemaphoreGive(g_littlefsMux);

    config.store.lastDlnaStation = 1;
    config.saveValue(&config.store.lastDlnaStation, (uint16_t)1);

    netserver.requestOnChange(GETINDEX, 0);
    netserver.requestOnChange(GETPLAYERMODE, 0);

    request->send(200, "application/json", "{\"ok\":true}");
  });

  /* ================= DLNA STATUS ================= */
  webserver.on("/dlna/status", HTTP_GET, [](AsyncWebServerRequest *request) {
    //DLNA modplus
    // Build után egyszer reseteljük a DLNA indexet 1-re, hogy a lista első eleme legyen aktív.
    static uint32_t s_appliedBuildVer = 0;
    if (!g_dlnaStatus.busy && g_dlnaStatus.ok && g_dlnaStatus.playlistVer != 0 && g_dlnaStatus.playlistVer != s_appliedBuildVer
        && strstr(g_dlnaStatus.msg, "build ok") != nullptr) {

      s_appliedBuildVer = g_dlnaStatus.playlistVer;

      Serial.println("[DLNA] Build completed → reset index to 1");
    }

    char buf[288];
    snprintf(
      buf, sizeof(buf), "{\"busy\":%s,\"ok\":%s,\"err\":%d,\"reqId\":%u,\"playlistVer\":%u,\"scanNext\":%u,\"scanTotal\":%u,\"msg\":\"%s\"}",
      g_dlnaStatus.busy ? "true" : "false", g_dlnaStatus.ok ? "true" : "false", g_dlnaStatus.err, (unsigned)g_dlnaStatus.reqId,
      (unsigned)g_dlnaStatus.playlistVer, (unsigned)g_dlnaStatus.scanNext, (unsigned)g_dlnaStatus.scanTotal, g_dlnaStatus.msg
    );

    // Cache OFF a statusra
    AsyncWebServerResponse *r = request->beginResponse(200, "application/json", buf);
    r->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    r->addHeader("Pragma", "no-cache");
    request->send(r);
  });

  webserver.on("/playlist/dlna", HTTP_GET, [](AsyncWebServerRequest *request) {
    bool resume = config.resumeAfterModeChange;

    config.store.playlistSource = PL_SRC_DLNA;
    config.saveValue(&config.store.playlistSource, (uint8_t)PL_SRC_DLNA);

    if (player.isRunning()) {
      player.sendCommand({PR_STOP, 0});
    }

    // A lista közben változhatott (build/append/szerkesztés), az index legyen friss
    config.indexDLNAPlaylist();

  #ifdef USE_SD
    if (config.getMode() == PM_SDCARD) {
      config.changeMode(PM_WEB);
    }
  #endif

    if (config.getMode() != PM_WEB) {
      config.changeMode(PM_WEB);
    } else {
      config.loadStation(config.store.lastDlnaStation);

      if (player_on_station_change)
        player_on_station_change();
    }

    if (resume) {
      Serial.println("[DLNA] Resume playback with DLNA playlist");
      player.sendCommand({PR_PLAY, (int)config.store.lastDlnaStation});
    }

    config.resumeAfterModeChange = false;

    netserver.requestOnChange(GETINDEX, 0);
    netserver.requestOnChange(GETPLAYERMODE, 0);

    request->send(200, "text/plain", "OK");
  });

  webserver.on("/playlist/web", HTTP_GET, [](AsyncWebServerRequest *request) {
    bool resume = config.resumeAfterModeChange;
    config.resumeAfterModeChange = player.isRunning();
    Serial.printf("[MODE] WEB enter, resume=%d\n", config.resumeAfterModeChange);

    config.store.playlistSource = PL_SRC_WEB;
    config.saveValue(&config.store.playlistSource, (uint8_t)PL_SRC_WEB);

    if (player.isRunning()) {
      player.sendCommand({PR_STOP, 0});
    }

    if (config.getMode() != PM_WEB) {
      config.changeMode(PM_WEB);
    } else {
      // nincs mode reset → csak visszatöltjük az indexet
      config.loadStation(config.lastStation());

      if (player_on_station_change) {
        player_on_station_change();
      }
    }

    if (resume) {
      Serial.println("[DLNA] Resume playback after browser exit");
      player.sendCommand({PR_PLAY, config.lastStation()});
    }
    config.resumeAfterModeChange = false;

    netserver.requestOnChange(GETINDEX, 0);
    netserver.requestOnChange(GETPLAYERMODE, 0);

    request->send(200, "text/plain", "OK");
  });

#endif

  auto sendWebFile = [](AsyncWebServerRequest *request, const char *plainPath, const char *gzipPath, const char *contentType) {
    File file = LittleFS.open(plainPath, "r");
    bool compressed = false;
    if (!file) {
      file = LittleFS.open(gzipPath, "r");
      compressed = true;
    }
    if (!file) {
      request->send(404, "text/plain", "Not found");
      return;
    }
    AsyncWebServerResponse *response = request->beginResponse(file, compressed ? gzipPath : plainPath, contentType);
    if (compressed) response->addHeader("Content-Encoding", "gzip");
    if (strcmp(plainPath, "/www/script.js") == 0) {
      response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    }
    request->send(response);
  };

  // Explicit handlers for critical UI assets to avoid stalled static responses on some builds.
  webserver.on("/script.js", HTTP_GET, [sendWebFile](AsyncWebServerRequest *request) {
    sendWebFile(request, "/www/script.js", "/www/script.js.gz", "application/javascript");
  });
  webserver.on("/style.css", HTTP_GET, [sendWebFile](AsyncWebServerRequest *request) {
    sendWebFile(request, "/www/style.css", "/www/style.css.gz", "text/css");
  });
  webserver.on("/theme.css", HTTP_GET, [sendWebFile](AsyncWebServerRequest *request) {
    sendWebFile(request, "/www/theme.css", "/www/theme.css.gz", "text/css");
  });
  webserver.on("/dragpl.js", HTTP_GET, [sendWebFile](AsyncWebServerRequest *request) {
    sendWebFile(request, "/www/dragpl.js", "/www/dragpl.js.gz", "application/javascript");
  });
  webserver.on("/bt.html", HTTP_GET, [sendWebFile](AsyncWebServerRequest *request) {
    sendWebFile(request, "/www/bt.html", "/www/bt.html.gz", "text/html");
  });

  webserver.on("/theme", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", config.themeToJson());
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    request->send(response);
  });

  webserver.on(
    "/theme", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      if (!request->_tempFile) {
        request->send(400, "application/json", "{\"error\":\"theme body missing\"}");
        return;
      }

      request->_tempFile.close();

      File file = LittleFS.open(TMP_PATH, "r");
      if (!file) {
        request->send(500, "application/json", "{\"error\":\"cannot read uploaded theme\"}");
        return;
      }

      String csv;
      csv.reserve(file.size() + 1);
      while (file.available()) {
        csv += file.readStringUntil('\n');
        csv += '\n';
      }
      file.close();
      LittleFS.remove(TMP_PATH);

      theme_t backup = config.theme;
      config.loadTheme();
      if (!config.applyThemeCsv(csv.c_str())) {
        config.theme = backup;
        request->send(400, "application/json", "{\"error\":\"invalid theme csv\"}");
        return;
      }

      if (!config.saveThemeToFile()) {
        config.theme = backup;
        request->send(500, "application/json", "{\"error\":\"cannot persist theme\"}");
        return;
      }

      display.putRequest(INVALIDATETHEMEWIDGETS, 0);
      display.putRequest(NEWMODE, CLEAR);
      display.putRequest(NEWMODE, PLAYER);

      request->send(200, "application/json", config.themeToJson());
    },
    nullptr,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      if (index == 0) {
        if (LittleFS.exists(TMP_PATH)) {
          LittleFS.remove(TMP_PATH);
        }
        request->_tempFile = LittleFS.open(TMP_PATH, "w");
      }

      if (request->_tempFile && len > 0) {
        request->_tempFile.write(data, len);
      }

      if (index + len == total && request->_tempFile) {
        request->_tempFile.flush();
      }
    }
  );

  webserver.on(
    "/theme", HTTP_PUT,
    [](AsyncWebServerRequest *request) {
      if (!request->_tempFile) {
        request->send(400, "application/json", "{\"error\":\"theme body missing\"}");
        return;
      }

      request->_tempFile.close();

      File file = LittleFS.open(TMP_PATH, "r");
      if (!file) {
        request->send(500, "application/json", "{\"error\":\"cannot read uploaded theme\"}");
        return;
      }

      String csv;
      csv.reserve(file.size() + 1);
      while (file.available()) {
        csv += file.readStringUntil('\n');
        csv += '\n';
      }
      file.close();
      LittleFS.remove(TMP_PATH);

      theme_t backup = config.theme;
      config.loadTheme();
      if (!config.applyThemeCsv(csv.c_str())) {
        config.theme = backup;
        request->send(400, "application/json", "{\"error\":\"invalid theme csv\"}");
        return;
      }

      displayMode_e currentMode = display.mode();
      if (currentMode == CLEAR) { currentMode = PLAYER; }

      display.putRequest(INVALIDATETHEMEWIDGETS, 0);

      display.putRequest(NEWMODE, CLEAR);
      display.putRequest(NEWMODE, currentMode);

      request->send(200, "application/json", config.themeToJson());
    },
    nullptr,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      if (index == 0) {
        if (LittleFS.exists(TMP_PATH)) {
          LittleFS.remove(TMP_PATH);
        }
        request->_tempFile = LittleFS.open(TMP_PATH, "w");
      }

      if (request->_tempFile && len > 0) {
        request->_tempFile.write(data, len);
      }

      if (index + len == total && request->_tempFile) {
        request->_tempFile.flush();
      }
    }
  );

  webserver.on("/theme", HTTP_DELETE, [](AsyncWebServerRequest *request) {
    config.loadTheme();
    LittleFS.remove(THEME_PATH);
    display.putRequest(NEWMODE, CLEAR);
    display.putRequest(NEWMODE, PLAYER);
    request->send(200, "application/json", config.themeToJson());
  });

  webserver.on("/settings.html", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_html);
    response->addHeader("Cache-Control", "max-age=31536000");
    request->send(response);
  });
  webserver.on("/update.html", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_html);
    response->addHeader("Cache-Control", "max-age=31536000");
    request->send(response);
  });
  webserver.on("/ir.html", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_html);
    response->addHeader("Cache-Control", "max-age=31536000");
    request->send(response);
  });
  webserver.on("/wifiset", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_html);
    response->addHeader("Cache-Control", "max-age=31536000");
    request->send(response);
  });

#ifdef SCREEN_CAPTURE_AVAILABLE
  // Screen capture: the frame buffer is only allocated between /screen/start and /screen/stop (or idle timeout).
  webserver.on("/screen/start", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response;
    if (screenCapture.start(display.width(), display.height())) {
      display.putRequest(REDRAWSCREEN);
      response = request->beginResponse(200, "application/json", String("{\"w\":") + screenCapture.width() + ",\"h\":" + screenCapture.height() + "}");
    } else {
      response = request->beginResponse(500, "application/json", "{\"error\":\"not enough memory\"}");
    }
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
  });
  webserver.on("/screen/frame", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!screenCapture.enabled()) {
      request->send(409, "application/json", "{\"error\":\"capture not started\"}");
      return;
    }
    screenCapture.touch();
    size_t total = 0;
    std::shared_ptr<uint8_t> frame = screenCapture.snapshot(total);
    if (!frame) {
      request->send(503, "application/json", "{\"error\":\"not enough memory\"}");
      return;
    }
    AsyncWebServerResponse *response = request->beginResponse(
      "application/octet-stream", total,
      [frame, total](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
        if (index >= total) return 0;
        size_t len = std::min(maxLen, total - index);
        memcpy(buffer, frame.get() + index, len);
        return len;
      });
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
  });
  webserver.on("/screen/stop", HTTP_ANY, [](AsyncWebServerRequest *request) {
    screenCapture.stop();
    request->send(200, "application/json", "{\"ok\":true}");
  });
#endif

#if IR_PIN != 255
  webserver.on("/ircodes.csv", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(200, "text/csv", buildIrCodesCsv());
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Content-Disposition", "attachment; filename=\"ircodes.csv\"");
    request->send(response);
  });

  webserver.on(
    "/ircodes.csv", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      if (!request->_tempFile) {
        request->send(400, "application/json", "{\"error\":\"csv body missing\"}");
        return;
      }

      request->_tempFile.close();
      File file = LittleFS.open(TMP_PATH, "r");
      if (!file) {
        request->send(500, "application/json", "{\"error\":\"cannot read uploaded csv\"}");
        return;
      }

      String csv;
      csv.reserve(file.size() + 1);
      while (file.available()) {
        csv += file.readStringUntil('\n');
        csv += '\n';
      }
      file.close();
      LittleFS.remove(TMP_PATH);

      String err;
      if (!importIrCodesCsv(csv, err)) {
        request->send(400, "application/json", "{\"error\":\"" + err + "\"}");
        return;
      }

      request->send(200, "application/json", "{\"ok\":true}");
    },
    nullptr,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      if (index == 0) {
        if (LittleFS.exists(TMP_PATH)) {
          LittleFS.remove(TMP_PATH);
        }
        request->_tempFile = LittleFS.open(TMP_PATH, "w");
      }

      if (request->_tempFile && len > 0) {
        request->_tempFile.write(data, len);
      }

      if (index + len == total && request->_tempFile) {
        request->_tempFile.flush();
      }
    }
  );
#endif

  webserver.on("/volcurve.csv", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(200, "text/csv", config.volumeCurveToCsv());
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Content-Disposition", "attachment; filename=\"volcurve.csv\"");
    request->send(response);
  });

  webserver.on(
    "/volcurve.csv", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      if (!request->_tempFile) {
        request->send(400, "application/json", "{\"error\":\"csv body missing\"}");
        return;
      }

      request->_tempFile.close();
      File file = LittleFS.open(TMP_PATH, "r");
      if (!file) {
        request->send(500, "application/json", "{\"error\":\"cannot read uploaded csv\"}");
        return;
      }

      String csv;
      csv.reserve(file.size() + 1);
      while (file.available()) {
        csv += file.readStringUntil('\n');
        csv += '\n';
      }
      file.close();
      LittleFS.remove(TMP_PATH);

      String importError;
      if (!config.applyVolumeCurveCsv(csv.c_str(), &importError)) {
        if (!importError.length()) {
          importError = "invalid volume curve csv";
        }
        importError.replace("\\", "\\\\");
        importError.replace("\"", "\\\"");
        request->send(400, "application/json", "{\"error\":\"" + importError + "\"}");
        return;
      }

      config.saveVolumeCurveToFile();
      request->send(200, "application/json", "{\"ok\":true}");
    },
    nullptr,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      if (index == 0) {
        if (LittleFS.exists(TMP_PATH)) {
          LittleFS.remove(TMP_PATH);
        }
        request->_tempFile = LittleFS.open(TMP_PATH, "w");
      }

      if (request->_tempFile && len > 0) {
        request->_tempFile.write(data, len);
      }

      if (index + len == total && request->_tempFile) {
        request->_tempFile.flush();
      }
    }
  );

  // A logó nagy (~59 KB), ezért a böngésző ne töltse le minden oldalnál újra.
  webserver.serveStatic("/logo.svg", LittleFS, "/www/logo.svg").setCacheControl("max-age=31536000");
  webserver.serveStatic("/", LittleFS, "/www/");
  webserver.begin();

  //if(strlen(config.store.mdnsname)>0)
  //  MDNS.begin(config.store.mdnsname);
  websocket.onEvent(onWsEvent);
  webserver.addHandler(&websocket);
  websocket.enable(true);            // mód
//websocket.setPingInterval(5000);     // 5 mp-enként ping
//websocket.setPongTimeout(3000);      // 3 mp-en belül válasz kell
#ifdef USE_DLNA  //DLNA mod
  dlna_worker_start();
#endif
  if (!quiet) {
    Serial.println("done");
  }
  return true;
}

size_t NetServer::chunkedHtmlPageCallback(uint8_t *buffer, size_t maxLen, size_t index) {
  File requiredfile;
  bool sdpl = strcmp(netserver.chunkedPathBuffer, PLAYLIST_SD_PATH) == 0;
  if (sdpl) {
    requiredfile = config.SDPLFS()->open(netserver.chunkedPathBuffer, "r");
  } else {
    requiredfile = LittleFS.open(netserver.chunkedPathBuffer, "r");
  }
  if (!requiredfile) {
#ifndef NETSERVER_LOOP1
    display.unlock();
#endif
    return 0;
  }
  size_t filesize = requiredfile.size();
  size_t needread = filesize - index;
  if (!needread) {
    requiredfile.close();
    display.unlock();
    return 0;
  }
#ifdef MAX_PL_READ_BYTES
  if (maxLen > MAX_PL_READ_BYTES) {
    maxLen = MAX_PL_READ_BYTES;
  }
#endif
  size_t canread = (needread > maxLen) ? maxLen : needread;
  DBGVB("[%s] seek to %d in %s and read %d bytes with maxLen=%d", __func__, index, netserver.chunkedPathBuffer, canread, maxLen);
  requiredfile.seek(index, SeekSet);
  requiredfile.read(buffer, canread);
  index += canread;
  if (requiredfile) {
    requiredfile.close();
  }
  return canread;
}

void NetServer::chunkedHtmlPage(const String &contentType, AsyncWebServerRequest *request, const char *path) {
  memset(chunkedPathBuffer, 0, sizeof(chunkedPathBuffer));
  strlcpy(chunkedPathBuffer, path, sizeof(chunkedPathBuffer) - 1);
  AsyncWebServerResponse *response;
#ifndef NETSERVER_LOOP1
  display.lock();
  // Guarantee the lock is released even if the client aborts/disconnects mid-transfer,
  // since the chunked callback may then never be called again to reach its normal EOF unlock.
  request->onDisconnect([]() {
    display.unlock();
  });
#endif
  response = request->beginChunkedResponse(contentType, chunkedHtmlPageCallback);
  if (strstr(path, ".csv") != nullptr) {
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  } else {
    response->addHeader("Cache-Control", "max-age=31536000");
  }
 #ifdef USE_DLNA
  if (strcmp(path, PLAYLIST_DLNA_PATH) == 0) {
    response->addHeader("Content-Disposition", "attachment; filename=\"playlist_dlna.csv\"");
  }
 #endif
  request->send(response);
}

#ifndef DSP_NOT_FLIPPED
  #define DSP_CAN_FLIPPED true
#else
  #define DSP_CAN_FLIPPED false
#endif
#if !defined(HIDE_WEATHER) && !defined(DUMMYDISPLAY)
  #define SHOW_WEATHER true
#else
  #define SHOW_WEATHER false
#endif

const char *getFormat(BitrateFormat _format) {
  switch (_format) {
    case BF_MP3:  return "MP3";
    case BF_AAC:  return "AAC";
    case BF_FLAC: return "FLC";
    case BF_OGG:  return "OGG";
    case BF_WAV:  return "WAV";
    case BF_VOR:  return "VOR";
    case BF_OPU:  return "OPU";
    default:      return "bitrate";
  }
}

void NetServer::processQueue() {
  if (nsQueue == NULL) {
    return;
  }
  nsRequestParams_t request;
  if (xQueueReceive(nsQueue, &request, NS_QUEUE_TICKS)) {
    uint8_t clientId = request.clientId;
    wsBuf[0] = '\0';
    switch (request.type) {
      case PLAYLIST: getPlaylist(clientId); break;
      case PLAYLISTSAVED:
      {
#ifdef USE_SD
        if (config.getMode() == PM_SDCARD) {
          //config.indexSDPlaylist();
          config.initSDPlaylist();
        }
#endif
#ifdef USE_DLNA  //DLNA mod
        if (config.getMode() == PM_WEB && config.store.playlistSource == PL_SRC_DLNA) {
          config.initDLNAPlaylist();
          getPlaylist(clientId);   // a böngésző ebből tölti újra a listát
          break;
        }
#endif
        if (config.getMode() == PM_WEB) {
          config.indexPlaylist();
          config.initPlaylist();
        }
        getPlaylist(clientId);
        break;
      }
      case GETACTIVE:
      {
        bool dbgact = false;
        const bool systemUiAvailable = (network.status == CONNECTED || network.status == SOFT_AP);
        //String act = F("\"group_wifi\",");
        nsBuf[0] = '\0';
        APPEND_GROUP("group_wifi");
        if (systemUiAvailable) {
          //act += F("\"group_system\",");
          APPEND_GROUP("group_system");
#ifdef USE_BLUETOOTH
          APPEND_GROUP("group_bt");
#endif
        }
        if (network.status == CONNECTED) {
          if (BRIGHTNESS_PIN != 255 || DSP_CAN_FLIPPED || dbgact) {
            APPEND_GROUP("group_display");
          }
#if defined(LCD_I2C) || defined(DSP_OLED)
          APPEND_GROUP("group_oled");
#endif
#ifdef SCREEN_CAPTURE_AVAILABLE
          APPEND_GROUP("group_screenshot");
#endif
#if !defined(HIDE_VU) && !defined(DUMMYDISPLAY)
          APPEND_GROUP("group_vu");
#endif
          if (BRIGHTNESS_PIN != 255 || dbgact) {
            APPEND_GROUP("group_brightness");
          }
          if (DSP_CAN_FLIPPED || dbgact) {
            APPEND_GROUP("group_tft");
          }
          if (TS_MODEL != TS_MODEL_UNDEFINED || dbgact) {
            APPEND_GROUP("group_touch");
          }
          APPEND_GROUP("group_timezone");
          if (SHOW_WEATHER || dbgact) {
            APPEND_GROUP("group_weather");
          }
          APPEND_GROUP("group_controls");
          if (ENC_BTNL != 255 || ENC2_BTNL != 255 || dbgact) {
            APPEND_GROUP("group_encoder");
          }
          if (IR_PIN != 255 || dbgact) {
            APPEND_GROUP("group_ir");
          }
#if RTCSUPPORTED
          APPEND_GROUP("group_rtc");
#else
          APPEND_GROUP("group_wortc");
#endif
        }
        size_t len = strlen(nsBuf);
        if (len > 0 && nsBuf[len - 1] == ',') {
          nsBuf[len - 1] = '\0';
        }

        snprintf(wsBuf, sizeof(wsBuf), "{\"act\":[%s]}", nsBuf);
        break;
      }
      case GETINDEX:
      {
        requestOnChange(STATION, clientId);
        requestOnChange(TITLE, clientId);
        requestOnChange(VOLUME, clientId);
        requestOnChange(EQUALIZER, clientId);
        requestOnChange(BALANCE, clientId);
        requestOnChange(BITRATE, clientId);
        requestOnChange(MODE, clientId);
        requestOnChange(SDINIT, clientId);
        requestOnChange(GETPLAYERMODE, clientId);
        if (config.getMode() == PM_SDCARD) {
          requestOnChange(SDPOS, clientId);
          requestOnChange(SDLEN, clientId);
          requestOnChange(SDSNUFFLE, clientId);
        } else if (config.isDlnaMode()) {
          requestOnChange(SDPOS, clientId);
          requestOnChange(SDLEN, clientId);
        }
        return;
        break;
      }

      case GETSYSTEM:
      {
        uint8_t quietFromH = static_cast<uint8_t>((config.store.clockTtsQuietFromMinutes / 60) % 24);
        uint8_t quietFromM = static_cast<uint8_t>(config.store.clockTtsQuietFromMinutes % 60);
        uint8_t quietToH = static_cast<uint8_t>((config.store.clockTtsQuietToMinutes / 60) % 24);
        uint8_t quietToM = static_cast<uint8_t>(config.store.clockTtsQuietToMinutes % 60);
        char quietFrom[6];
        char quietTo[6];
        quietFrom[0] = static_cast<char>('0' + (quietFromH / 10));
        quietFrom[1] = static_cast<char>('0' + (quietFromH % 10));
        quietFrom[2] = ':';
        quietFrom[3] = static_cast<char>('0' + (quietFromM / 10));
        quietFrom[4] = static_cast<char>('0' + (quietFromM % 10));
        quietFrom[5] = '\0';
        quietTo[0] = static_cast<char>('0' + (quietToH / 10));
        quietTo[1] = static_cast<char>('0' + (quietToH % 10));
        quietTo[2] = ':';
        quietTo[3] = static_cast<char>('0' + (quietToM / 10));
        quietTo[4] = static_cast<char>('0' + (quietToM % 10));
        quietTo[5] = '\0';
        int wsPos = snprintf(
          wsBuf,
          sizeof(wsBuf),
          "{\"sst\":%d,\"aif\":%d,\"showssid\":%d,\"vu\":%d,\"vupeak\":%d,\"vubox\":%d,\"softr\":%d,\"wifiminrssi\":%d,\"vut\":%d,\"mdns\":\"%s\",\"ipaddr\":\"%s\", \"watchdog\": %d, \"stallwatchdog\": %d, "
          "\"nameday\": %d, \"clocktts\": %d, \"clockttslang\": \"%.2s\", \"clockttsinterval\": %u, ",
          config.isSmartStartEnabled(), config.store.audioinfo, config.store.showSsid, config.store.vumeter, config.store.vuPeak, config.store.vuBidirectional, config.store.softapdelay, config.store.wifiMinRssi, config.vuRefLevel, config.store.mdnsname,
          config.ipToStr(WiFi.localIP()), config.store.watchdog, config.store.stallWatchdog, config.store.nameday,
          config.store.clockTtsEnabled, config.store.clockTtsLanguage, static_cast<unsigned int>(config.store.clockTtsIntervalMinutes)
        );
        if (wsPos > 0 && static_cast<size_t>(wsPos) < sizeof(wsBuf)) {
          snprintf(
            wsBuf + wsPos,
            sizeof(wsBuf) - static_cast<size_t>(wsPos),
            "\"clockttsnostream\": %d, \"clockttsquietenabled\": %d, \"clockttsquietfrom\": \"%s\", \"clockttsquietto\": \"%s\" }",
            config.store.clockTtsOnlyWhenNoStream,
            config.store.clockTtsQuietHoursEnabled,
            quietFrom,
            quietTo
          );
        }
        break;
      }
      case GETSCREEN:
  sprintf(
    wsBuf,
    "{\"flip\":%d,\"inv\":%d,\"nump\":%d,\"plmc\":%d,\"dcc\":%d,\"slrt\":%d,\"tsf\":%d,\"tsd\":%d,\"dspon\":%d,"
    "\"tsmx\":%d,\"tsmy\":%d,"
    "\"br\":%d,\"con\":%d,"
    "\"scre\":%d,\"scrt\":%d,\"scrb\":%d,"
    "\"scrpe\":%d,\"scrpt\":%d,\"scrpb\":%d,"
    "\"fadeenabled\":%d,\"fadestartdelay\":%d,\"fadetarget\":%d,\"fadestep\":%d"
    "}",
    config.store.flipscreen,
    config.store.invertdisplay,
    config.store.numplaylist,
    config.store.playlistMovingCursor,
    config.store.directChannelChange,
    config.store.stationsListReturnTime,
    config.store.fliptouch,
    config.store.dbgtouch,
    config.store.dspon,
    config.store.xTouchMirroring,
    config.store.yTouchMirroring,
    config.store.brightness,
    config.store.contrast,
    config.store.screensaverEnabled,
    config.store.screensaverTimeout,
    config.store.screensaverBlank,
    config.store.screensaverPlayingEnabled,
    config.store.screensaverPlayingTimeout,
    config.store.screensaverPlayingBlank,
    config.store.fadeEnabled,
    config.store.fadeStartDelay,
    config.store.fadeTarget,
    config.store.fadeStep
  );
  break;
      case GETTIMEZONE:
      {
        const bool monoEnabled = (config.store.clockFontStyle == CLOCKFONT_STYLE_DIGI7) && config.store.clockFontMono;
        sprintf(
          wsBuf, "{\"tzrule\":\"%s\",\"sntp1\":\"%s\",\"sntp2\":\"%s\",\"timeint\":%d,\"timeintrtc\":%d,\"dateformat\":%d,\"clockfont\":%u,\"clockfontmono\":%d,\"clockampm\":%d}",
          config.store.tzRule, config.store.sntp1, config.store.sntp2,
          config.store.timeSyncInterval, config.store.timeSyncIntervalRTC, config.store.dateFormat,
          static_cast<unsigned int>(config.store.clockFontStyle), monoEnabled, config.store.clockAmPmStyle
        );
        break;
      }
      case GETWEATHER:
        sprintf(
          wsBuf, "{\"wen\":%d,\"wlat\":\"%s\",\"wlon\":\"%s\",\"wint\":%d}", config.store.showweather, config.store.weatherlat,
          config.store.weatherlon, config.store.weatherSyncInterval
        );
        break;
      case GETCONTROLS:
      {
        const bool dualEncodersConfigured = (ENC_BTNL != 255 && ENC_BTNR != 255) && (ENC2_BTNL != 255 && ENC2_BTNR != 255);
        sprintf(
          wsBuf, "{\"irtl\":%d,\"encind\":%d,\"encindavail\":%d,\"skipup\":%d}", config.store.irtlp,
          dualEncodersConfigured ? config.store.encodersIndependent : 0, dualEncodersConfigured, config.store.skipPlaylistUpDown
        );
        break;
      }
      case DSPON: sprintf(wsBuf, "{\"dspontrue\":%d}", 1); break;
      case STATION:
        requestOnChange(STATIONNAME, clientId);
        requestOnChange(ITEM, clientId);
        break;
      case STATIONNAME:
        sprintf(wsBuf, "{\"payload\":[{\"id\":\"nameset\", \"value\": \"%s\"}]}", config.station.name);
        Serial.printf("##CLI.NAMESET#: %s\r\n", config.station.name);
        break;
      case ITEM:        sprintf(wsBuf, "{\"current\": %d}", config.lastStation()); break;
      case TITLE:
        sprintf(wsBuf, "{\"payload\":[{\"id\":\"meta\", \"value\": \"%s\"}]}", config.station.title);
        Serial.printf("##CLI.META#: %s\r\n> ", config.station.title);
        break;
      case VOLUME:
        sprintf(wsBuf, "{\"payload\":[{\"id\":\"volume\", \"value\": %d}]}", config.store.volume);
        Serial.printf("##CLI.VOL#: %d\r\n", config.store.volume);
        break;
      case NRSSI: {
#ifdef USE_BLUETOOTH
        const int btRssi = bluetooth.remoteInputRssi();
        const bool btSignalActive = config.getMode() == PM_BLUETOOTH;
#else
        const int btRssi = -127;
        const bool btSignalActive = false;
#endif
        sprintf(
          wsBuf, "{\"btSignalActive\":%s,\"payload\":[{\"id\":\"rssi\", \"value\": %d}, {\"id\":\"btrssi\", \"value\": %d}, {\"id\":\"heap\", \"value\": %d}]}",
          btSignalActive ? "true" : "false", rssi, btRssi,
          (player.isRunning() && config.store.audioinfo) ? (int)(100 * player.inBufferFilled() / playerBufMax) : 0
        ); /*rssi = 255;*/
        break;
      }
      case SDPOS:
        //"módosítás" Itt adja át az SD kártya pozícióját a csúszkához és a számlálóhoz.
        sprintf(
          wsBuf, "{\"sdpos\": %lu,\"sdtpos\": %lu,\"sdtend\": %lu}", player.getAudioFilePosition(), player.getAudioCurrentTime(), player.getAudioFileDuration()
        );
        //Serial.printf("netserver.cpp-->wsBuf: %s \n", wsBuf);
        break;
      // Az mp3 fájlon belül a zenekezdeti byte és utolsó byte pozíciója.
      case SDLEN:
        sprintf(wsBuf, "{\"sdmin\": %lu,\"sdmax\": %lu}", player.sd_min, player.sd_max);  // Az audionanlersben kap értéket.
        //Serial.printf("netserver.cpp-->wsBuf: %s \n", wsBuf);
        break;
      case SDSNUFFLE: sprintf(wsBuf, "{\"snuffle\": %d}", config.store.sdsnuffle); break;
      case BITRATE:
        sprintf(
          wsBuf, "{\"payload\":[{\"id\":\"bitrate\", \"value\": %d}, {\"id\":\"fmt\", \"value\": \"%s\"}]}", config.station.bitrate, getFormat(config.configFmt)
        );
        break;
      case MODE: {
        bool isPlaying = player.status() == PLAYING;
#ifdef USE_BLUETOOTH
        if (config.getMode() == PM_BLUETOOTH) isPlaying = bluetooth.playing();
#endif
        sprintf(wsBuf, "{\"payload\":[{\"id\":\"playerwrap\", \"value\": \"%s\"}]}", isPlaying ? "playing" : "stopped");
        break;
      }
      case EQUALIZER:
        sprintf(
          wsBuf, "{\"payload\":[{\"id\":\"bass\", \"value\": %d}, {\"id\": \"middle\", \"value\": %d}, {\"id\": \"trebble\", \"value\": %d}]}",
          config.store.bass, config.store.middle, config.store.trebble
        );
        break;
      case BALANCE: sprintf(wsBuf, "{\"payload\":[{\"id\": \"balance\", \"value\": %d}]}", config.store.balance); break;
      case GETVOLCURVE:
      {
        wsBuf[0] = '\0';
        strcat(wsBuf, "{\"payload\":[");
        for (int i = 1; i <= 21; i++) {
          char item[48];
          snprintf(item, sizeof(item), "{\"id\":\"vc%d\",\"value\":%d}%s", i, (int)player.getVolumeCurveDbPoint(i), (i < 21) ? "," : "");
          strcat(wsBuf, item);
        }
        strcat(wsBuf, "]}");
        break;
      }
      case SDINIT:  sprintf(wsBuf, "{\"sdinit\": %d}", SDC_CS != 255); break;
      case GETPLAYERMODE:
      {  //DLNA mod
#ifdef USE_BLUETOOTH
        if (config.getMode() == PM_BLUETOOTH) {
          sprintf(wsBuf, "{\"playermode\": \"modebt\"}");
        } else
#endif
#ifdef USE_DLNA
        if (config.getMode() == PM_WEB && config.store.playlistSource == PL_SRC_DLNA) {
          sprintf(wsBuf, "{\"playermode\": \"modedlna\"}");
        } else
#endif
          if (config.getMode() == PM_SDCARD) {
          sprintf(wsBuf, "{\"playermode\": \"modesd\"}");
        } else {
          sprintf(wsBuf, "{\"playermode\": \"modeweb\"}");
        }
        break;
      }
#ifdef USE_SD
      case CHANGEMODE: config.changeMode(config.newConfigMode);

  #ifdef USE_DLNA  //DLNA modplus
        if (config.resumeAfterModeChange) {
          uint16_t st = (config.getMode() == PM_SDCARD)
                          ? config.store.lastSdStation
                          : (config.store.playlistSource == PL_SRC_DLNA ? config.store.lastDlnaStation : config.store.lastStation);

          Serial.printf("[MODE] Resume playback → station %u\n", st);
          player.sendCommand({PR_PLAY, st});
          config.resumeAfterModeChange = false;
        }
  #endif  //DLNA modplus
        return;
        break;
#endif
      default: break;
    }
    if (strlen(wsBuf) > 0) {
      if (clientId == 0) {
        websocket.textAll(wsBuf);
      } else {
        websocket.text(clientId, wsBuf);
      }
#ifdef MQTT_ROOT_TOPIC
      if (clientId == 0 && (request.type == STATION || request.type == ITEM || request.type == TITLE || request.type == MODE)) {
        mqttPublishStatus();
      }
      if (clientId == 0 && request.type == VOLUME) {
        mqttPublishVolume();
      }
#endif
    }
  }
}

void NetServer::loop() {
  if (network.status == SDREADY) {
    return;
  }
  if (shouldReboot) {
    Serial.println("Rebooting...");
    delay(100);
    ESP.restart();
  }
  processQueue();
  updateWifiScanCache();
#ifdef SCREEN_CAPTURE_AVAILABLE
  if (screenCapture.idleFor(120000)) screenCapture.stop();
#endif
  websocket.cleanupClients();
  switch (importRequest) {
    case IMPL:
      importPlaylist();
      importRequest = IMDONE;
      break;
    case IMWIFI:
      config.saveWifi();
      importRequest = IMDONE;
      break;
    default: break;
  }
  static uint32_t lastPing = 0;

if (millis() - lastPing > 5000) {  // 5 mp
    lastPing = millis();

    if (websocket.count() > 0) {
        websocket.textAll("{\"ping\":1}");
    }
}
static uint32_t lastWsActivity = 0;

// ha van kliens, frissítjük az aktivitást
if (websocket.count() > 0) {
    lastWsActivity = millis();
}

// ha 15 mp óta nincs aktivitás → zárjuk
if (millis() - lastWsActivity > 15000 && websocket.count() > 0) {
    Serial.println("[WS] Force reconnect");
    websocket.closeAll();
}

}

#if IR_PIN != 255
void NetServer::irToWs(const char *protocol, uint64_t irvalue) {
  wsBuf[0] = '\0';
  sprintf(wsBuf, "{\"ircode\": %llu, \"protocol\": \"%s\"}", irvalue, protocol);
  websocket.textAll(wsBuf);
}

void NetServer::irValsToWs() {
  if (!irRecordEnable) {
    return;
  }
  wsBuf[0] = '\0';
  sprintf(
    wsBuf, "{\"irvals\": [%llu, %llu, %llu]}", config.ircodes.irVals[config.irBtnId][0], config.ircodes.irVals[config.irBtnId][1],
    config.ircodes.irVals[config.irBtnId][2]
  );
  websocket.textAll(wsBuf);
}
#endif

#ifdef USE_BLUETOOTH
void copyJsonEscaped(const char* input, char* output, size_t outputSize) {
  if (!output || outputSize == 0) return;
  size_t out = 0;
  if (!input) input = "";
  for (size_t in = 0; input[in] != '\0' && out + 1 < outputSize; ++in) {
    const unsigned char c = static_cast<unsigned char>(input[in]);
    if ((c == '"' || c == '\\') && out + 2 < outputSize) {
      output[out++] = '\\';
      output[out++] = static_cast<char>(c);
    } else if (c >= 0x20) {
      output[out++] = static_cast<char>(c);
    }
  }
  output[out] = '\0';
}

void sendWsPayload(uint8_t clientId, const char* payload) {
  if (clientId == 0) {
    websocket.textAll(payload);
  } else {
    websocket.text(clientId, payload);
  }
}

void NetServer::btSourceStateToWs(uint8_t clientId, const char* role,
                                  uint8_t a2dpState, bool scanning,
                                  bool connectPending, const char* address,
                                  const char* name) {
  char escapedName[132];
  char escapedCodec[36];
  char payload[576];
  copyJsonEscaped(name, escapedName, sizeof(escapedName));
#ifdef USE_BLUETOOTH
  const bool routePending = bluetooth.sourceOutputRoutePending();
  const bool ready = bluetooth.sourceUiReady();
  const int btEnabled = bluetooth.moduleBluetoothEnabled();
  const int autoConnect = bluetooth.moduleAutoConnect();
  const char* codec = bluetooth.streamCodec();
  const unsigned long sampleRate = bluetooth.sourceCodecSampleRate();
  const bool activeRole = role && strcmp(role, "source/output") == 0;
  const int battery = activeRole ? bluetooth.remoteBatteryLevel() : -1;
  const char* batteryAddress = activeRole
                                   ? bluetooth.remoteBatteryAddress() : "";
#else
  const bool routePending = false;
  const bool ready = false;
  const int btEnabled = -1;
  const int autoConnect = -1;
  const char* codec = "";
  const unsigned long sampleRate = 0;
  const int battery = -1;
  const char* batteryAddress = "";
#endif
  copyJsonEscaped(codec, escapedCodec, sizeof(escapedCodec));
  snprintf(payload, sizeof(payload),
           "{\"btoutput\":{\"role\":\"%s\",\"a2dp\":%u,\"scanning\":%s,"
           "\"pending\":%s,\"playing\":%s,\"routePending\":%s,\"rolePending\":%s,\"inputActive\":%s,"
           "\"ready\":%s,"
           "\"btEnabled\":%d,\"autoConnect\":%d,\"route\":%u,\"address\":\"%s\",\"name\":\"%s\","
           "\"trimDb\":%d,\"codec\":\"%s\",\"sampleRate\":%lu,\"battery\":%d,"
           "\"batteryAddress\":\"%s\"}}",
           role ? role : "unknown", static_cast<unsigned>(a2dpState),
           scanning ? "true" : "false",
           connectPending ? "true" : "false",
           player.isRunning() ? "true" : "false",
           routePending ? "true" : "false", bluetooth.roleTransitionBusy() ? "true" : "false",
           config.getMode() == PM_BLUETOOTH ? "true" : "false",
           ready ? "true" : "false", btEnabled, autoConnect,
           static_cast<unsigned>(bluetooth.sourceOutputMode()),
           address ? address : "", escapedName, static_cast<int>(config.store.btSourceTrimDb),
           escapedCodec, sampleRate,
           battery, batteryAddress ? batteryAddress : "");
  sendWsPayload(clientId, payload);
}

void NetServer::btSourceTrimToWs(uint8_t clientId, const char* message, bool error) {
  char escapedMessage[192];
  char payload[272];
  copyJsonEscaped(message, escapedMessage, sizeof(escapedMessage));
  snprintf(payload, sizeof(payload),
           "{\"bttrim\":{\"db\":%d,\"error\":%s,\"message\":\"%s\"}}",
           static_cast<int>(config.store.btSourceTrimDb),
           error ? "true" : "false", escapedMessage);
  sendWsPayload(clientId, payload);
}

void NetServer::btInputStateToWs(uint8_t clientId, const char* role,
                                 uint8_t a2dpState, const char* desiredAlias,
                                 const char* moduleName, bool aliasPending,
                                 bool aliasSynchronized, bool controlPending,
                                 int8_t discoverable, const char* address,
                                 const char* connectedName, const char* codec,
                                 uint32_t sampleRate, const char* message, bool error) {
  char escapedAlias[68];
  char escapedModuleName[68];
  char escapedConnectedName[132];
  char escapedCodec[36];
  char escapedMessage[160];
  // Worst case with every bounded, JSON-escaped field populated is about
  // 667 bytes. Keep headroom for the terminator and small schema additions.
  char payload[736];
  copyJsonEscaped(desiredAlias, escapedAlias, sizeof(escapedAlias));
  copyJsonEscaped(moduleName, escapedModuleName, sizeof(escapedModuleName));
  copyJsonEscaped(connectedName, escapedConnectedName, sizeof(escapedConnectedName));
  copyJsonEscaped(codec, escapedCodec, sizeof(escapedCodec));
  copyJsonEscaped(message, escapedMessage, sizeof(escapedMessage));
#ifdef USE_BLUETOOTH
  const bool activeRole = role && strcmp(role, "sink/input") == 0;
  const int battery = activeRole ? bluetooth.remoteBatteryLevel() : -1;
  const char* batteryAddress = activeRole
                                   ? bluetooth.remoteBatteryAddress() : "";
#else
  const int battery = -1;
  const char* batteryAddress = "";
#endif
  const int written = snprintf(
      payload, sizeof(payload),
      "{\"btinput\":{\"role\":\"%s\",\"a2dp\":%u,"
      "\"alias\":\"%s\",\"current\":\"%s\","
      "\"pending\":%s,\"synchronized\":%s,\"controlPending\":%s,\"rolePending\":%s,\"inputActive\":%s,"
      "\"discoverable\":%d,\"volume\":%u,\"address\":\"%s\",\"name\":\"%s\","
      "\"codec\":\"%s\",\"sampleRate\":%lu,\"battery\":%d,"
      "\"batteryAddress\":\"%s\","
      "\"error\":%s,\"message\":\"%s\"}}",
      role ? role : "unknown", static_cast<unsigned>(a2dpState),
      escapedAlias, escapedModuleName,
      aliasPending ? "true" : "false",
      aliasSynchronized ? "true" : "false",
      controlPending ? "true" : "false", bluetooth.roleTransitionBusy() ? "true" : "false",
      config.getMode() == PM_BLUETOOTH ? "true" : "false",
      static_cast<int>(discoverable), static_cast<unsigned>(config.store.volume), address ? address : "",
      escapedConnectedName, escapedCodec,
      static_cast<unsigned long>(sampleRate), battery,
      batteryAddress ? batteryAddress : "", error ? "true" : "false", escapedMessage);
  if (written < 0 || static_cast<size_t>(written) >= sizeof(payload)) {
    log_e("##[WEBUI]# Bluetooth input JSON exceeded its bounded payload buffer");
    return;
  }
  sendWsPayload(clientId, payload);
}

void NetServer::btInputPairedStateToWs(uint8_t clientId, const char* event,
                                       uint8_t count, const char* message) {
  char escapedMessage[160];
  char payload[280];
  copyJsonEscaped(message, escapedMessage, sizeof(escapedMessage));
  snprintf(payload, sizeof(payload),
           "{\"btpaired\":{\"event\":\"%s\",\"count\":%u,"
           "\"message\":\"%s\"}}",
           event ? event : "error", static_cast<unsigned>(count),
           escapedMessage);
  sendWsPayload(clientId, payload);
}

void NetServer::btInputPairedDeviceToWs(uint8_t clientId, uint8_t index,
                                        uint16_t profile, const char* address,
                                        const char* name) {
  char escapedName[132];
  char payload[300];
  copyJsonEscaped(name, escapedName, sizeof(escapedName));
  snprintf(payload, sizeof(payload),
           "{\"btpaired\":{\"event\":\"device\",\"index\":%u,"
           "\"profile\":%u,\"address\":\"%s\",\"name\":\"%s\"}}",
           static_cast<unsigned>(index), static_cast<unsigned>(profile),
           address ? address : "", escapedName);
  sendWsPayload(clientId, payload);
}

void NetServer::btSourceScanStateToWs(uint8_t clientId, const char* event,
                                      uint8_t count, const char* message) {
  char escapedMessage[192];
  char payload[300];
  copyJsonEscaped(message, escapedMessage, sizeof(escapedMessage));
  snprintf(payload, sizeof(payload),
           "{\"btscan\":{\"event\":\"%s\",\"count\":%u,\"message\":\"%s\"}}",
           event ? event : "error", static_cast<unsigned>(count), escapedMessage);
  sendWsPayload(clientId, payload);
}

void NetServer::btSourceScanDeviceToWs(uint8_t clientId, const char* address,
                                       const char* name, int16_t rssi) {
  char escapedName[132];
  char payload[280];
  copyJsonEscaped(name, escapedName, sizeof(escapedName));
  snprintf(payload, sizeof(payload),
           "{\"btscan\":{\"event\":\"device\",\"address\":\"%s\","
           "\"name\":\"%s\",\"rssi\":%d}}",
           address ? address : "", escapedName, static_cast<int>(rssi));
  sendWsPayload(clientId, payload);
}

#endif

void NetServer::onWsMessage(void *arg, uint8_t *data, size_t len, uint8_t clientId) {
  AwsFrameInfo *info = (AwsFrameInfo *)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
    if (config.parseWsCommand((const char *)data, _wscmd, _wsval, 65)) {
      if (strcmp(_wscmd, "ping") == 0) {
        websocket.text(clientId, "{\"pong\": 1}");
        return;
      }
      // Tone settings (trebble/middle/bass)
      if (strcmp(_wscmd, "trebble") == 0) {
        int8_t valb = atoi(_wsval);
        config.setTone(config.store.bass, config.store.middle, valb);
        return;
      }
      if (strcmp(_wscmd, "middle") == 0) {
        int8_t valb = atoi(_wsval);
        config.setTone(config.store.bass, valb, config.store.trebble);
        return;
      }
      if (strcmp(_wscmd, "bass") == 0) {
        int8_t valb = atoi(_wsval);
        config.setTone(valb, config.store.middle, config.store.trebble);
        return;
      }
      if (strcmp(_wscmd, "submitplaylistdone") == 0) {
#ifdef MQTT_ROOT_TOPIC
        //mqttplaylistticker.attach(5, mqttplaylistSend);
        timekeeper.waitAndDo(5, mqttplaylistSend);
#endif
        if (player.isRunning()) {
          player.sendCommand({PR_PLAY, -config.lastStation()});
        }
        return;
      }

#ifdef USE_DLNA  //DLNA mod
      // ===== WEB playlist aktiválás =====
      if (strcmp(_wscmd, "playlist") == 0 && strcmp(_wsval, "web") == 0) {

        Serial.println("[WEB] Switch to WEB playlist");

        config.store.playlistSource = PL_SRC_WEB;
        config.saveValue(&config.store.playlistSource, (uint8_t)PL_SRC_WEB);

        config.indexPlaylist();
        config.initPlaylist();

        netserver.requestOnChange(GETINDEX, 0);
        netserver.requestOnChange(GETPLAYERMODE, 0);

        return;
      }
      // ===== DLNA playlist aktiválás =====
      if (strcmp(_wscmd, "playlist") == 0 && strcmp(_wsval, "dlna") == 0) {

        Serial.println("[WEB] Switch to DLNA playlist");

        config.store.playlistSource = PL_SRC_DLNA;
        config.saveValue(&config.store.playlistSource, (uint8_t)PL_SRC_DLNA);

        config.initDLNAPlaylist();

        netserver.requestOnChange(GETINDEX, 0);
        netserver.requestOnChange(GETPLAYERMODE, 0);

        return;
      }
#endif

      if (cmd.exec(_wscmd, _wsval, clientId)) {
        return;
      }
    }
  }
}

void NetServer::getPlaylist(uint8_t clientId) {
  //sprintf(nsBuf, "{\"file\": \"http://%s%s\"}", config.ipToStr(WiFi.localIP()), PLAYLIST_PATH);
  sprintf(nsBuf, "{\"file\": \"http://%s%s\"}", config.ipToStr(WiFi.localIP()), REAL_PLAYL);  //DLNA mod
  if (clientId == 0) {
    websocket.textAll(nsBuf);
  } else {
    websocket.text(clientId, nsBuf);
  }
}

int NetServer::_readPlaylistLine(File &file, char *line, size_t size) {
  int bytesRead = file.readBytesUntil('\n', line, size);
  if (bytesRead > 0) {
    line[bytesRead] = 0;
    if (line[bytesRead - 1] == '\r') {
      line[bytesRead - 1] = 0;
    }
  }
  return bytesRead;
}

bool NetServer::importPlaylist() {
  if (config.getMode() == PM_SDCARD) {
    return false;
  }
  //player.sendCommand({PR_STOP, 0});
  File tempfile = LittleFS.open(TMP_PATH, "r");
  if (!tempfile) {
    return false;
  }
#ifdef USE_DLNA
  const char *targetPath = config.store.playlistSource == PL_SRC_DLNA ? PLAYLIST_DLNA_PATH : PLAYLIST_PATH;
#else
  const char *targetPath = PLAYLIST_PATH;
#endif
  char linePl[BUFLEN * 3];
  int sOvol;
  _readPlaylistLine(tempfile, linePl, sizeof(linePl) - 1);
  if (config.parseCSV(linePl, nsBuf, sizeof(nsBuf), nsBuf2, sizeof(nsBuf2), sOvol)) {
    tempfile.close();
    LittleFS.rename(TMP_PATH, targetPath);
    requestOnChange(PLAYLISTSAVED, 0);
    return true;
  }
  if (config.parseJSON(linePl, nsBuf, sizeof(nsBuf), nsBuf2, sizeof(nsBuf2), sOvol)) {
    File playlistfile = LittleFS.open(targetPath, "w");
    snprintf(linePl, sizeof(linePl) - 1, "%s\t%s\t%d", nsBuf, nsBuf2, 0);
    playlistfile.println(linePl);
    while (tempfile.available()) {
      _readPlaylistLine(tempfile, linePl, sizeof(linePl) - 1);
      if (config.parseJSON(linePl, nsBuf, sizeof(nsBuf), nsBuf2, sizeof(nsBuf2), sOvol)) {
        snprintf(linePl, sizeof(linePl) - 1, "%s\t%s\t%d", nsBuf, nsBuf2, 0);
        playlistfile.println(linePl);
      }
    }
    playlistfile.flush();
    playlistfile.close();
    tempfile.close();
    LittleFS.remove(TMP_PATH);
    requestOnChange(PLAYLISTSAVED, 0);
    return true;
  }
  tempfile.close();
  LittleFS.remove(TMP_PATH);
  return false;
}

void NetServer::requestOnChange(requestType_e request, uint8_t clientId) {
  if (nsQueue == NULL) {
    return;
  }
  nsRequestParams_t nsrequest;
  nsrequest.type = request;
  nsrequest.clientId = clientId;
  xQueueSend(nsQueue, &nsrequest, NSQ_SEND_DELAY);
}

void NetServer::resetQueue() {
  if (nsQueue != NULL) {
    xQueueReset(nsQueue);
  }
}

void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
  if (fs_api_http::handle_manager_upload_chunk(request, filename, index, data, len, final)) {
    return;
  }

  static int freeSpace = 0;
  if (request->url() == "/upload") {
    if (!index) {
      if (filename != "tempwifi.csv") {
        //player.sendCommand({PR_STOP, 0});
#ifdef USE_DLNA
        if (config.store.playlistSource == PL_SRC_DLNA) {
          if (LittleFS.exists(PLAYLIST_DLNA_PATH)) {
            LittleFS.remove(PLAYLIST_DLNA_PATH);
          }
          if (LittleFS.exists(INDEX_DLNA_PATH)) {
            LittleFS.remove(INDEX_DLNA_PATH);
          }
        } else
#endif
        {
          if (LittleFS.exists(PLAYLIST_PATH)) {
            LittleFS.remove(PLAYLIST_PATH);
          }
          if (LittleFS.exists(INDEX_PATH)) {
            LittleFS.remove(INDEX_PATH);
          }
        }
        if (LittleFS.exists(PLAYLIST_SD_PATH)) {
          LittleFS.remove(PLAYLIST_SD_PATH);
        }
        if (LittleFS.exists(INDEX_SD_PATH)) {
          LittleFS.remove(INDEX_SD_PATH);
        }
      }
      freeSpace = (float)LittleFS.totalBytes() / 100 * 68 - LittleFS.usedBytes();
      request->_tempFile = LittleFS.open(TMP_PATH, "w");
    } else {
    }
    if (len) {
      if (freeSpace > index + len) {
        request->_tempFile.write(data, len);
      }
    }
    if (final) {
      request->_tempFile.close();
      freeSpace = 0;
    }
  } else if (request->url() == "/update") {
    if (!index) {
      int target = (request->getParam("updatetarget", true)->value() == "littlefs") ? U_LITTLEFS : U_FLASH;
      Serial.printf("Update Start: %s\n", filename.c_str());
      player.beginUpdate();
      display.putRequest(UPDSTATUS, target == U_LITTLEFS ? UPD_FILESYSTEM : UPD_FIRMWARE);  // (MB) update screen
      display.putRequest(NEWMODE, UPDATING);
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, target)) {
        Update.printError(Serial);
        player.endUpdate();
        request->send(200, "text/html", updateError());
      }
    }
    if (!Update.hasError()) {
      if (Update.write(data, len) != len) {
        Update.printError(Serial);
        request->send(200, "text/html", updateError());
      }
    }
    {  // (MB) progress on the radio screen; contentLength() is the whole upload, so near the end it may show 99%, 100% comes with UPD_DONE
      static int lastPct = -1;
      if (!index) { lastPct = -1; }
      const size_t total = request->contentLength();
      if (total > 0) {
        const int pct = (int)((uint64_t)(index + len) * 100 / total);
        if (pct != lastPct) {
          lastPct = pct;
          display.putRequest(UPDPROGRESS, pct);
        }
      }
    }
    if (final) {
      if (Update.end(true)) {
        Serial.printf("Update Success: %uB\n", index + len);
        display.putRequest(UPDSTATUS, UPD_DONE);  // (MB)
      } else {
        Update.printError(Serial);
        player.endUpdate();
        request->send(200, "text/html", updateError());
        display.putRequest(UPDSTATUS, UPD_ERROR);  // (MB)
      }
    }
  } else {  // "/webboard"
    DBGVB("File: %s, size:%u bytes, index: %u, final: %s\n", filename.c_str(), len, index, final ? "true" : "false");
    String safeFilename = filename;
    safeFilename.replace("\\", "/");
    int slashPos = safeFilename.lastIndexOf('/');
    if (slashPos >= 0) {
      safeFilename = safeFilename.substring(slashPos + 1);
    }
    String lowerFilename = safeFilename;
    lowerFilename.toLowerCase();
    if (safeFilename.length() == 0) {
      g_webboardUploadHadError = true;
      return;
    }
    if (!index) {
      player.sendCommand({PR_STOP, 0});
      String spath = "/www/";
      if (!LittleFS.exists("/www")) {
        LittleFS.mkdir("/www");
      }
      if (lowerFilename == "playlist.csv" || lowerFilename == "wifi.csv" || lowerFilename == "volcurve.csv") {
        spath = "/data/";
        if (!LittleFS.exists("/data")) {
          LittleFS.mkdir("/data");
        }
      } else if (lowerFilename.endsWith(".vlw")) {
        spath = "/fonts/";
        if (!LittleFS.exists("/fonts")) {
          LittleFS.mkdir("/fonts");
        }
      } else if (lowerFilename.endsWith(".png") || lowerFilename.endsWith(".jpg") || lowerFilename.endsWith(".jpeg")
                 || lowerFilename.endsWith(".gif") || lowerFilename.endsWith(".webp") || lowerFilename.endsWith(".bmp")
                 || lowerFilename.endsWith(".svg") || lowerFilename.endsWith(".ico")) {
        spath = "/images/";
        if (!LittleFS.exists("/images")) {
          LittleFS.mkdir("/images");
        }
      }
      request->_tempFile = LittleFS.open(spath + safeFilename, "w");
      if (!request->_tempFile) {
        g_webboardUploadHadError = true;
        Serial.printf("[WEBBOARD] open failed: %s\n", (spath + safeFilename).c_str());
      }
    }
    if (len && request->_tempFile) {
      if (request->_tempFile.write(data, len) != len) {
        g_webboardUploadHadError = true;
      }
    }
    if (final && request->_tempFile) {
      request->_tempFile.close();
      if (lowerFilename == "playlist.csv") {
        config.indexPlaylist();
      } else if (lowerFilename == "volcurve.csv") {
        config.loadVolumeCurveFromFile();
      }
    }
  }
}

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT: /*netserver.requestOnChange(STARTUP, client->id()); */
      if (config.store.audioinfo) {
        Serial.printf("[WEBSOCKET] client #%lu connected from %s\n", client->id(), config.ipToStr(client->remoteIP()));
      }
      break;
    case WS_EVT_DISCONNECT:
      if (config.store.audioinfo) {
        Serial.printf("[WEBSOCKET] client #%lu disconnected\n", client->id());
      }
      break;
    case WS_EVT_DATA:  netserver.onWsMessage(arg, data, len, client->id()); break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR: break;
  }
}
void handleNotFound(AsyncWebServerRequest *request) {
#if defined(HTTP_USER) && defined(HTTP_PASS)
  if (network.status == CONNECTED) {
    if (request->url() == "/logout") {
      request->send(401);
      return;
    }
  }
  if (!request->authenticate(HTTP_USER, HTTP_PASS)) {
    return request->requestAuthentication();
  }
#endif
  if (shouldRedirectEmptyFsRequest(request)) {
    request->redirect("/");
    return;
  }
  if (request->url() == "/emergency") {
    request->send_P(200, "text/html", emergency_form);
    return;
  }
  if (request->method() == HTTP_POST && request->url() == "/webboard" && config.emptyFS) {
    if (g_webboardUploadHadError) {
      Serial.println("[WEBBOARD] Upload had file write/open error, staying on webboard page");
      g_webboardUploadHadError = false;
      request->redirect("/webboard");
      return;
    }

    if (!hasRequiredWebboardFiles()) {
      Serial.println("[WEBBOARD] Upload incomplete, required /www and /fonts files are missing");
      request->redirect("/webboard");
      return;
    }

    request->redirect("/");
    ESP.restart();
    return;
  }
  if (request->method() == HTTP_GET) {
    //DLNA mod
#ifdef USE_DLNA
    if (request->method() == HTTP_GET && (request->url().startsWith("/data/dlna_") || request->url() == PLAYLIST_DLNA_PATH)) {

      String path = request->url();
      Serial.printf("[DLNA][HTTP] GET %s\n", path.c_str());

      if (!LittleFS.exists(path)) {
        request->send(404, "text/plain", "DLNA file not found");
        return;
      }

      String type = "text/plain";
      if (path.endsWith(".json")) {
        type = "application/json";
      } else if (path.endsWith(".csv")) {
        type = "text/plain";
      }

      AsyncWebServerResponse *dlnaResp = request->beginResponse(LittleFS, path, type);
      dlnaResp->addHeader("Cache-Control", "no-store");
      request->send(dlnaResp);
      return;
    }
#endif
    DBGVB("[%s] client ip=%s request of %s", __func__, config.ipToStr(request->client()->remoteIP()), request->url().c_str());
    if (
      strcmp(request->url().c_str(), PLAYLIST_PATH) == 0 || strcmp(request->url().c_str(), SSIDS_PATH) == 0 || strcmp(request->url().c_str(), INDEX_PATH) == 0
      || strcmp(request->url().c_str(), TMP_PATH) == 0 || strcmp(request->url().c_str(), PLAYLIST_SD_PATH) == 0
      || strcmp(request->url().c_str(), INDEX_SD_PATH) == 0 || strcmp(request->url().c_str(), VOLCURVE_PATH) == 0
#ifdef USE_DLNA  //DLNA mod
      || strcmp(request->url().c_str(), PLAYLIST_DLNA_PATH) == 0 || strcmp(request->url().c_str(), INDEX_DLNA_PATH) == 0
#endif
    ) {
#ifdef MQTT_ROOT_TOPIC
      if (strcmp(request->url().c_str(), PLAYLIST_PATH) == 0) {
        while (mqttplaylistblock) {
          vTaskDelay(5);
        }
      }
#endif
      /* if(strcmp(request->url().c_str(), PLAYLIST_PATH) == 0 && config.getMode()==PM_SDCARD){
        netserver.chunkedHtmlPage("application/octet-stream", request, PLAYLIST_SD_PATH);
      }else{
        netserver.chunkedHtmlPage("application/octet-stream", request, request->url().c_str());
      }*/
      if (strcmp(request->url().c_str(), PLAYLIST_PATH) == 0) {
        netserver.chunkedHtmlPage("application/octet-stream", request, REAL_PLAYL);  //DLNA mod
        return;
      }

      if (strcmp(request->url().c_str(), INDEX_PATH) == 0) {
        netserver.chunkedHtmlPage("application/octet-stream", request, REAL_INDEX);  //DLNA mod
        return;
      }
      netserver.chunkedHtmlPage("application/octet-stream", request, request->url().c_str());
      return;
    }  // if (strcmp(request->url().c_str(), PLAYLIST_PATH) == 0 ||
  }  // if (request->method() == HTTP_GET)

  if (request->method() == HTTP_POST) {
    if (request->url() == "/webboard") {
      request->redirect("/");
      return;
    }  // <--post files from /data/www
    if (request->url() == "/upload") {  // <--upload playlist.csv or wifi.csv
      if (fs_api_http::handle_manager_upload_post(request)) {
        return;
      }
      if (request->hasParam("plfile", true, true)) {
        netserver.importRequest = IMPL;
        request->send(200);
      } else if (request->hasParam("wifile", true, true)) {
        netserver.importRequest = IMWIFI;
        request->send(200);
      } else {
        request->send(404);
      }
      return;
    }
    if (request->url() == "/update") {  // <--upload firmware
      shouldReboot = !Update.hasError();
      AsyncWebServerResponse *response = request->beginResponse(200, "text/plain", shouldReboot ? "OK" : updateError());
      response->addHeader("Connection", "close");
      request->send(response);
      return;
    }
  }  // if (request->method() == HTTP_POST)

  if (request->url() == "/favicon.ico") {
    request->send(200, "image/x-icon", "data:,");
    return;
  }
  if (request->url() == "/wifiscan") {
    startWifiScanIfNeeded();
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", g_wifiScanCache);
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("X-WiFi-Scan-Running", g_wifiScanRunning ? "1" : "0");
    request->send(response);
    return;
  }
  if (request->url() == "/variables.js") {  //DLNA mod
    snprintf(
      netserver.nsBuf, sizeof(netserver.nsBuf),
      "var fwVersion='%s';\n"
      "var themeCsvVersion='%s';\n"
      "var formAction='%s';\n"
      "var playMode='%s';\n"
    "var isStaConnected=%d;\n"
      "var dlnaSupported=%d;\n"
      "var btSupported=%d;\n",
      FW_VERSION, THEME_CSV_VERSION, (network.status == CONNECTED && !config.emptyFS) ? "webboard" : "", (network.status == CONNECTED) ? "player" : "ap",
    (network.status == CONNECTED) ? 1 : 0,
#ifdef USE_DLNA
      1,
#else
      0,
#endif
#ifdef USE_BLUETOOTH
      1
#else
      0
#endif
    );
      AsyncWebServerResponse *response = request->beginResponse(200, "application/javascript", netserver.nsBuf);
      response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
      response->addHeader("Pragma", "no-cache");
      response->addHeader("Expires", "0");
      request->send(response);
    return;
  }
      if (strcmp(request->url().c_str(), "/settings.html") == 0 || strcmp(request->url().c_str(), "/update.html") == 0
        || strcmp(request->url().c_str(), "/ir.html") == 0 || strcmp(request->url().c_str(), "/wifiset") == 0) {
    //request->send_P(200, "text/html", index_html);
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_html);
    response->addHeader("Cache-Control", "max-age=31536000");
    request->send(response);
    return;
  }
  if (request->method() == HTTP_GET && request->url() == "/webboard") {
    request->send_P(200, "text/html", emptyfs_html);
    return;
  }
  Serial.print("Not Found: ");
  Serial.println(request->url());
  request->send(404, "text/plain", "Not found");
}

void handleIndex(AsyncWebServerRequest *request) {
  if (config.emptyFS) {
    if (request->url() == "/" && request->method() == HTTP_GET) {
      request->send_P(200, "text/html", emptyfs_html);
      return;
    }
    if (request->url() == "/" && request->method() == HTTP_POST) {
      String ssid = request->hasParam("ssid", true) ? request->getParam("ssid", true)->value() : request->arg("ssid");
      String pass = request->hasParam("pass", true) ? request->getParam("pass", true)->value() : request->arg("pass");
      ssid.trim();
      pass.trim();
      if (ssid.length() > 0) {
        netserver.nsBuf[0] = '\0';
        snprintf(netserver.nsBuf, sizeof(netserver.nsBuf), "%s\t%s", ssid.c_str(), pass.c_str());
        AsyncWebServerResponse *response = request->beginResponse(200, "text/html", "<html><head><meta http-equiv='refresh' content='10;url=/'></head><body style='background:#000;color:#4b95d6;text-align:center;padding:50px;font-family:sans-serif;'><h2>Wi-Fi saved. Restarting...</h2></body></html>");
        response->addHeader("Connection", "close");
        request->send(response);
        config.saveWifiCredentials(netserver.nsBuf);
        return;
      }
      request->redirect("/");
      return;
    }
    Serial.print("Not Found: ");
    Serial.println(request->url());
    request->send(404, "text/plain", "Not found");
    return;
  }  // end if(config.emptyFS)
#if defined(HTTP_USER) && defined(HTTP_PASS)
  if (network.status == CONNECTED) {
    if (!request->authenticate(HTTP_USER, HTTP_PASS)) {
      return request->requestAuthentication();
    }
  }
#endif
  if (strcmp(request->url().c_str(), "/") == 0 && request->params() == 0) {
    AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_html);
    response->addHeader("Cache-Control", "max-age=31536000");
    request->send(response);
    return;
  }
  if (network.status == CONNECTED) {
    int paramsNr = request->params();
    if (paramsNr == 1) {
      AsyncWebParameter *p = request->getParam(0);
      if (cmd.exec(p->name().c_str(), p->value().c_str())) {
        if (p->name() == "reset" || p->name() == "clearlittlefs") {
          request->redirect("/");
        }
        if (p->name() == "clearlittlefs") {
          delay(100);
          ESP.restart();
        }
        request->send(200, "text/plain", "");
        return;
      }
    }
    if (request->hasArg("trebble") && request->hasArg("middle") && request->hasArg("bass")) {
      config.setTone(request->getParam("bass")->value().toInt(), request->getParam("middle")->value().toInt(), request->getParam("trebble")->value().toInt());
      request->send(200, "text/plain", "");
      return;
    }
    if (request->hasArg("sleep")) {
      int sford = request->getParam("sleep")->value().toInt();
      int safterd = request->hasArg("after") ? request->getParam("after")->value().toInt() : 0;
      if (sford > 0 && safterd >= 0) {
        request->send(200, "text/plain", "");
        config.sleepForAfter(sford, safterd);
        return;
      }
    }
    request->send(404, "text/plain", "Not found");

  } else {
    request->send(404, "text/plain", "Not found");
  }
}
