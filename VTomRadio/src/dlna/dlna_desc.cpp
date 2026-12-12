#include "../core/options.h"
#ifdef USE_DLNA

#include "dlna_desc.h"
#include "dlna_http_guard.h"
#include <WiFiClient.h>
#include <HTTPClient.h>

bool DlnaDescription::fetchBody(const String& url, String& body, int* httpCode, uint16_t connectMs, uint16_t readMs) {
  if (httpCode) *httpCode = -1;

  DlnaHttpGuard lock;
  if (!lock.ok) {
    Serial.println("[DLNA] HTTP mutex timeout");
    return false;
  }

  HTTPClient http;
  WiFiClient client;
  http.setConnectTimeout(connectMs);
  http.setTimeout(readMs);

  if (!http.begin(client, url)) {
    Serial.println("[DLNA] HTTP begin failed");
    return false;
  }

  int code = http.GET();
  if (httpCode) *httpCode = code;
  if (code != HTTP_CODE_OK) {
    Serial.printf("[DLNA] HTTP error: %d\n", code);
    http.end();
    return false;
  }

  // Teljes body: a stream.available() alapú olvasás TCP szegmentálásnál idő előtt kilépett
  body = http.getString();
  http.end();
  return true;
}

bool DlnaDescription::resolveControlURL(const String& descUrl, String& outControlUrl, int* httpCode) {
  outControlUrl = "";

  Serial.printf("[DLNA] GET %s\n", descUrl.c_str());

  String body, controlPath;
  if (!fetchBody(descUrl, body, httpCode)) return false;

  if (!parseBody(body, controlPath)) {
    Serial.println("[DLNA] ContentDirectory not found");
    return false;
  }

  if (controlPath.startsWith("http://") || controlPath.startsWith("https://")) {
    outControlUrl = controlPath;
  } else {
    if (!controlPath.startsWith("/")) controlPath = "/" + controlPath;
    outControlUrl = extractBaseUrl(descUrl) + controlPath;
  }

  return true;
}

bool DlnaDescription::fetchFriendlyName(const String& descUrl, char* out, size_t outSize) {
  if (!out || !outSize) return false;
  out[0] = 0;

  String body;
  // The name is only a label: a slow server must not stall the whole search
  if (!fetchBody(descUrl, body, nullptr, 1000, 1500)) return false;

  int a = body.indexOf("<friendlyName>");
  int b = body.indexOf("</friendlyName>");
  if (a < 0 || b <= a) return false;

  String name = body.substring(a + 14, b);
  name.trim();
  name.replace("&amp;", "&");
  name.replace("&lt;", "<");
  name.replace("&gt;", ">");
  name.replace("&quot;", "'");
  name.replace("&apos;", "'");
  // A név JSON-ba kerül: a törést okozó karaktereket eldobjuk
  name.replace("\"", "'");
  name.replace("\\", "/");
  strlcpy(out, name.c_str(), outSize);
  for (char* p = out; *p; p++) {
    if ((uint8_t)*p < 0x20) *p = ' ';
  }
  return out[0] != 0;
}

// Sortörés-független: a ContentDirectory service blokkját keresi meg
bool DlnaDescription::parseBody(const String& body, String& outControlPath) {
  int pos = 0;
  while (true) {
    int s1 = body.indexOf("<service>", pos);
    if (s1 < 0) return false;
    int s2 = body.indexOf("</service>", s1);
    if (s2 < 0) return false;
    pos = s2 + 10;

    String blk = body.substring(s1, s2);
    if (blk.indexOf(":service:ContentDirectory:") < 0) continue;

    int a = blk.indexOf("<controlURL>");
    int b = blk.indexOf("</controlURL>");
    if (a < 0 || b <= a) continue;

    outControlPath = blk.substring(a + 12, b);
    outControlPath.trim();
    return outControlPath.length() > 0;
  }
}


String DlnaDescription::extractBaseUrl(const String& fullUrl) {
  // http://IP:PORT/desc/device.xml → http://IP:PORT
  int idx = fullUrl.indexOf('/', 8); // 8 = after http://
  if (idx > 0) return fullUrl.substring(0, idx);
  return fullUrl;
}
#endif // USE_DLNA