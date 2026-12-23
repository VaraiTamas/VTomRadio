#include "../core/options.h"
#ifdef USE_DLNA

#include "dlna_service.h"
#include "dlna_ssdp.h"
#include "dlna_desc.h"
#include "dlna_index.h"
#include "dlna_worker.h"
#include "dlna_settings.h"
#include "../core/network.h"
#include "../core/player.h"

static char s_controlUrl[192] = {0};
static portMUX_TYPE s_controlUrlMux = portMUX_INITIALIZER_UNLOCKED;

// Szálbiztos: a puffer másolása spinlock alatt, a String építése azon kívül
String dlnaGetControlUrl() {
  char tmp[sizeof(s_controlUrl)];
  portENTER_CRITICAL(&s_controlUrlMux);
  memcpy(tmp, s_controlUrl, sizeof(tmp));
  portEXIT_CRITICAL(&s_controlUrlMux);
  return String(tmp);
}

static void dlnaSetControlUrl(const char* url) {
  char tmp[sizeof(s_controlUrl)];
  strlcpy(tmp, url ? url : "", sizeof(tmp));
  portENTER_CRITICAL(&s_controlUrlMux);
  memcpy(s_controlUrl, tmp, sizeof(tmp));
  portEXIT_CRITICAL(&s_controlUrlMux);
}

static bool s_serviceStarted = false;
static uint32_t s_reqId = 1;
bool g_dlnaReady = false;

// Szerverbeállítás módosítása után a régi control URL nem érvényes
void dlnaClearControlUrl() {
  dlnaSetControlUrl("");
  g_dlnaReady = false;
}

bool dlnaInit(const String& rootObjectId, String& err) {

  g_dlnaReady = false;
  // A régi control URL megmarad az újrainicializálás végéig, így a böngészés közben nem lesz átmenetileg "not initialized" (503)

  player.sendCommand({PR_STOP, 0});

  DlnaSSDP ssdp;
  DlnaDescription desc;
  DlnaIndex idx;

  String descUrl;
  String controlUrl = dlnaGetControlUrl();

  uint32_t lastYield = millis();

  // Már ismert control URL esetén kihagyjuk az SSDP keresést és a leírás letöltését;
  // csak akkor derítjük fel újra a szervert, ha a gyökér lekérdezés nem sikerül.
  if (controlUrl.length() && idx.buildContainerIndex(controlUrl, rootObjectId)) {
    vTaskDelay(1);
    g_dlnaReady = true;
    return true;
  }
  controlUrl = "";

  const DlnaSettings cfg = dlnaSettingsGet();
  bool found = false;

  // Ismert IP + port: közvetlenül, SSDP nélkül próbáljuk a gyakori leíró útvonalakat
  if (cfg.host[0] && cfg.port) {
    static const char* const kDescPaths[] = {"/desc/device.xml", "/rootDesc.xml", "/description.xml", "/DeviceDescription.xml"};
    for (const char* path : kDescPaths) {
      int code = 0;
      descUrl = String("http://") + cfg.host + ":" + cfg.port + path;
      if (desc.resolveControlURL(descUrl, controlUrl, &code)) { found = true; break; }
      if (code <= 0) break;   // a szerver nem érhető el, nincs értelme tovább próbálkozni
      vTaskDelay(1);
    }
  }

  if (!found) {
    if (!ssdp.resolve(cfg.host, cfg.port, descUrl)) {
      err = cfg.host[0] ? "Server not found (check IP and port)" : "No DLNA server found on the network";
      return false;
    }

    if (millis() - lastYield > 50) {
      vTaskDelay(1);
      lastYield = millis();
    }

    for (int i = 0; i < 3; i++) {
      if (desc.resolveControlURL(descUrl, controlUrl)) {
        found = true;
        break;
      }

      vTaskDelay(pdMS_TO_TICKS(500));   // ✔ delay helyett
    }
  }

  if (!found || !controlUrl.length()) {
    err = "ContentDirectory not found";
    Serial.println("[DLNA] ERROR: ContentDirectory control URL not resolved");
    return false;
  }

  Serial.printf("[DLNA] ContentDirectory control URL: %s\n", controlUrl.c_str());

  if (!idx.buildContainerIndex(controlUrl, rootObjectId)) {
    err = "Root container browse failed";
    return false;
  }

  // biztos yield a végén is
  vTaskDelay(1);

  dlnaSetControlUrl(controlUrl.c_str());
  g_dlnaReady = true;

  return true;
}

// A talált szerverek JSON listája: {"servers":[{"ip":"..","port":N,"name":".."}]}
size_t dlnaDiscover(String& json) {
  DlnaSSDP ssdp;
  DlnaDescription desc;
  DlnaServerInfo list[8];

  const size_t n = ssdp.discover(list, 8, 3000);

  json = "{\"servers\":[";
  for (size_t i = 0; i < n; i++) {
    char msg[40];
    snprintf(msg, sizeof(msg), "reading server %u/%u", (unsigned)(i + 1), (unsigned)n);
    dlna_status_progress(msg);

    if (!desc.fetchFriendlyName(list[i].location, list[i].name, sizeof(list[i].name))) {
      strlcpy(list[i].name, "DLNA server", sizeof(list[i].name));
    }
    if (i) json += ',';
    json += "{\"ip\":\"";
    json += list[i].ip;
    json += "\",\"port\":";
    json += (unsigned)list[i].port;
    json += ",\"name\":\"";
    for (const char* p = list[i].name; *p; ++p) {
      if (*p == '"' || *p == '\\') json += '\\';
      if ((unsigned char)*p >= 0x20) json += *p;
    }
    json += "\"}";
    vTaskDelay(1);
  }
  json += "]}";
  return n;
}

void dlna_service_begin() {
  if (s_serviceStarted) return;
  s_serviceStarted = true;

  dlna_worker_start();
}

uint32_t dlna_next_reqId() {
  uint32_t v = s_reqId++;
  if (v == 0) v = s_reqId++; // 0 ne legyen
  return v;
}

bool dlna_isBusy() {
  return g_dlnaStatus.busy;
}

#endif   // USE_DLNA
