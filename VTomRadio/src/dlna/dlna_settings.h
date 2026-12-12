#pragma once
#include "../core/options.h"
#include <Arduino.h>

#ifdef USE_DLNA

// Runtime DLNA server settings (stored in LittleFS, editable on dlna.html)
struct DlnaSettings {
  char host[16];    // IPv4 text; empty = discover any media server (SSDP)
  uint16_t port;    // 0 = automatic (SSDP)
  char root[48];    // ContentDirectory object ID where browsing starts ("0" = server root)
};

void dlnaSettingsLoad();
DlnaSettings dlnaSettingsGet();
// Validates, then stores in RAM and LittleFS. On failure err points to a static message.
bool dlnaSettingsSave(const String& host, long port, const String& root, const char*& err);
// JSON object for the web UI: {"host":"..","port":0,"root":".."}
String dlnaSettingsJson();

#endif // USE_DLNA
