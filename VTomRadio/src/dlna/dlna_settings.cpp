#include "../core/options.h"
#ifdef USE_DLNA

#include "dlna_settings.h"
#include "dlna_worker.h"
#include <LittleFS.h>

#define DLNA_SETTINGS_PATH "/data/dlna_server.cfg"

static DlnaSettings s_cfg = {"", 0, "0"};
static portMUX_TYPE s_cfgMux = portMUX_INITIALIZER_UNLOCKED;

static bool validRoot(const String& s) {
  if (!s.length() || s.length() >= sizeof(s_cfg.root)) return false;
  for (size_t i = 0; i < s.length(); i++) {
    const char c = s[i];
    if (!isalnum((unsigned char)c) && !strchr("_-.$:{}@~/", c)) return false;
  }
  return true;
}

static bool sanitize(String host, long port, String root, DlnaSettings& out, const char*& err) {
  host.trim();
  root.trim();
  if (!root.length()) root = "0";

  out = {};
  if (host.length()) {
    IPAddress ip;
    if (!ip.fromString(host)) { err = "Invalid IP address"; return false; }
    strlcpy(out.host, ip.toString().c_str(), sizeof(out.host));
  }
  if (port < 0 || port > 65535) { err = "Invalid port"; return false; }
  if (port && !host.length()) { err = "A port needs a server IP address"; return false; }
  out.port = (uint16_t)port;
  if (!validRoot(root)) { err = "Invalid root folder ID"; return false; }
  strlcpy(out.root, root.c_str(), sizeof(out.root));
  return true;
}

DlnaSettings dlnaSettingsGet() {
  DlnaSettings tmp;
  portENTER_CRITICAL(&s_cfgMux);
  tmp = s_cfg;
  portEXIT_CRITICAL(&s_cfgMux);
  return tmp;
}

void dlnaSettingsLoad() {
  String host, port, root;
  {
    File f = LittleFS.open(DLNA_SETTINGS_PATH, "r");
    if (!f) return;
    host = f.readStringUntil('\n');
    port = f.readStringUntil('\n');
    root = f.readStringUntil('\n');
    f.close();
  }

  DlnaSettings cfg;
  const char* err = nullptr;
  if (!sanitize(host, port.toInt(), root, cfg, err)) {
    Serial.printf("[DLNA] ignoring stored server settings: %s\n", err);
    return;
  }
  portENTER_CRITICAL(&s_cfgMux);
  s_cfg = cfg;
  portEXIT_CRITICAL(&s_cfgMux);
  Serial.printf("[DLNA] server settings: host='%s' port=%u root='%s'\n", cfg.host, (unsigned)cfg.port, cfg.root);
}

bool dlnaSettingsSave(const String& host, long port, const String& root, const char*& err) {
  DlnaSettings cfg;
  if (!sanitize(host, port, root, cfg, err)) return false;

  if (g_littlefsMux && xSemaphoreTake(g_littlefsMux, pdMS_TO_TICKS(1000)) != pdTRUE) {
    err = "Storage busy, try again";
    return false;
  }
  bool ok = false;
  File f = LittleFS.open(DLNA_SETTINGS_PATH, "w");
  if (f) {
    ok = f.printf("%s\n%u\n%s\n", cfg.host, (unsigned)cfg.port, cfg.root) > 0;
    f.close();
  }
  if (g_littlefsMux) xSemaphoreGive(g_littlefsMux);

  if (!ok) { err = "Could not save settings"; return false; }

  portENTER_CRITICAL(&s_cfgMux);
  s_cfg = cfg;
  portEXIT_CRITICAL(&s_cfgMux);
  return true;
}

String dlnaSettingsJson() {
  const DlnaSettings c = dlnaSettingsGet();
  char buf[128];
  snprintf(buf, sizeof(buf), "{\"host\":\"%s\",\"port\":%u,\"root\":\"%s\"}", c.host, (unsigned)c.port, c.root);
  return String(buf);
}

#endif // USE_DLNA
