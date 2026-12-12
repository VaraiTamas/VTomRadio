#pragma once

#include <Arduino.h>
#include <WiFiUdp.h>

struct DlnaServerInfo {
  char ip[16];
  uint16_t port;
  char name[48];       // friendlyName (filled in by the caller)
  char location[128];  // device description URL
};

class DlnaSSDP {
public:
  // expectedHost: empty = accept any server; expectedPort: 0 = any port
  bool resolve(const char* expectedHost, uint16_t expectedPort, String& outDescUrl);
  // Collects every MediaServer answering within listenMs; returns the number of unique servers
  size_t discover(DlnaServerInfo* out, size_t maxServers, uint32_t listenMs);

private:
  WiFiUDP _udp;

  bool sendSearch(const char* expectedHost);
  bool readResponse(String& outUrl);
  bool receiveResponse(const char* expectedHost, uint16_t expectedPort, String& outDescUrl);
  bool parseLocation(const String& response, String& outUrl);
};
