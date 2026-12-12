#include "../core/options.h"
#ifdef USE_DLNA
#include <WiFi.h>
#include "dlna_ssdp.h"

static const IPAddress SSDP_ADDR(239,255,255,250);
static const uint16_t SSDP_PORT = 1900;

// http://IP[:PORT]/path -> host, port (80 when the port is missing)
static bool splitUrl(const String& url, String& host, uint16_t& port) {
  if (!url.startsWith("http://")) return false;
  int end = url.indexOf('/', 7);
  if (end < 0) end = url.length();
  const String auth = url.substring(7, end);
  const int colon = auth.indexOf(':');
  if (colon >= 0) {
    host = auth.substring(0, colon);
    port = (uint16_t)auth.substring(colon + 1).toInt();
  } else {
    host = auth;
    port = 80;
  }
  return host.length() > 0;
}

bool DlnaSSDP::resolve(const char* expectedHost, uint16_t expectedPort, String& outDescUrl) {
  outDescUrl = "";

 
_udp.stop();

  // sima UDP socket (nem multicast API!)
  if (!_udp.begin(0)) {
    Serial.println("[DLNA][SSDP] UDP begin failed");
    return false;
  }

  if (!sendSearch(expectedHost)) {
    _udp.stop();
    return false;
  }

  unsigned long start = millis();
  while (millis() - start < 3500) {
    if (receiveResponse(expectedHost, expectedPort, outDescUrl)) {
      _udp.stop();
      return true;
    }
    delay(10);
  }

  _udp.stop();
  Serial.println("[DLNA][SSDP] timeout");
  return false;
}

size_t DlnaSSDP::discover(DlnaServerInfo* out, size_t maxServers, uint32_t listenMs) {
  size_t count = 0;
  _udp.stop();
  if (!_udp.begin(0)) {
    Serial.println("[DLNA][SSDP] UDP begin failed");
    return 0;
  }
  sendSearch(nullptr);

  // MX is 1 s, so servers answer within about a second: once some have answered and it
  // has gone quiet, waiting for the full window only adds delay.
  const unsigned long start = millis();
  unsigned long lastFound = start;
  bool resent = false;
  while (millis() - start < listenMs && count < maxServers) {
    const unsigned long now = millis();
    if (count > 0 && now - start > 1200 && now - lastFound > 500) break;
    if (count == 0 && !resent && now - start > 800) {
      sendSearch(nullptr);   // UDP is lossy: repeat the query once if nothing answered yet
      resent = true;
    }

    String url, host;
    uint16_t port;
    if (!readResponse(url)) {
      delay(10);
      continue;
    }
    if (!splitUrl(url, host, port) || host.length() >= sizeof(out[0].ip)) continue;

    bool dup = false;
    for (size_t i = 0; i < count; i++) {
      if (host == out[i].ip && port == out[i].port) { dup = true; break; }
    }
    if (dup || url.length() >= sizeof(out[0].location)) continue;

    lastFound = millis();
    DlnaServerInfo& s = out[count++];
    s = {};
    strlcpy(s.ip, host.c_str(), sizeof(s.ip));
    s.port = port;
    strlcpy(s.location, url.c_str(), sizeof(s.location));
  }

  _udp.stop();
  Serial.printf("[DLNA][SSDP] discovered %u server(s)\n", (unsigned)count);
  return count;
}

bool DlnaSSDP::sendSearch(const char* expectedHost) {
  const char* msg =
    "M-SEARCH * HTTP/1.1\r\n"
    "HOST: 239.255.255.250:1900\r\n"
    "MAN: \"ssdp:discover\"\r\n"
    "MX: 1\r\n"
    "ST: urn:schemas-upnp-org:device:MediaServer:1\r\n"
    "\r\n";

  // Az ismert szervernek közvetlenül is elküldjük: a multicast válasz véletlenszerű (MX) késleltetéssel érkezik.
  IPAddress host;
  if (expectedHost && strlen(expectedHost) && host.fromString(expectedHost)) {
    _udp.beginPacket(host, SSDP_PORT);
    _udp.write((const uint8_t*)msg, strlen(msg));
    _udp.endPacket();
  }

  _udp.beginPacket(SSDP_ADDR, SSDP_PORT);
  _udp.write((const uint8_t*)msg, strlen(msg));
  _udp.endPacket();

  Serial.println("[DLNA][SSDP] M-SEARCH sent");
  return true;
}

bool DlnaSSDP::readResponse(String& outUrl) {
  int size = _udp.parsePacket();
  if (!size) return false;

  // FIX: String összefűzés helyett fix buffer (heap-fragmentáció ellen)
  static char buf[1600];
  int n = 0;
  while (_udp.available() && n < (int)sizeof(buf) - 1) {
    buf[n++] = (char)_udp.read();
  }
  buf[n] = 0;
  String response(buf);

  if (!response.startsWith("HTTP/1.1 200")) return false;
  return parseLocation(response, outUrl);
}

bool DlnaSSDP::receiveResponse(const char* expectedHost, uint16_t expectedPort, String& outDescUrl) {
  String url;
  if (!readResponse(url)) return false;

  if (expectedHost && strlen(expectedHost)) {
    String host;
    uint16_t port;
    if (!splitUrl(url, host, port) || host != expectedHost || (expectedPort && port != expectedPort)) {
      Serial.println("[DLNA][SSDP] response ignored (host mismatch)");
      return false;
    }
  }

  outDescUrl = url;
  Serial.printf("[DLNA][SSDP] FOUND: %s\n", outDescUrl.c_str());
  return true;
}

bool DlnaSSDP::parseLocation(const String& response, String& outUrl) {
/*  int idx = response.indexOf("\nLOCATION:");
  if (idx < 0) idx = response.indexOf("\nLocation:");*/

  // case-insensitive keresés durván, de stabilan
  int idx = response.indexOf("\nLOCATION:");
  if (idx < 0) idx = response.indexOf("\nLocation:");
  if (idx < 0) idx = response.indexOf("\nlocation:");

  if (idx < 0) return false;

  int start = response.indexOf(":", idx) + 1;
  int end   = response.indexOf("\r", start);
  if (start <= 0 || end <= start) return false;

  outUrl = response.substring(start, end);
  outUrl.trim();
  return true;
}
#endif // USE_DLNA