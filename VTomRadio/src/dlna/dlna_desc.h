#pragma once
#include <Arduino.h>

class DlnaDescription {
public:
  // descUrl = pl. http://IP:PORT/desc/device.xml
  // httpCode (opcionális): HTTP státusz, <= 0 ha a szerver nem érhető el
  bool resolveControlURL(const String& descUrl, String& outControlUrl, int* httpCode = nullptr);
  bool fetchFriendlyName(const String& descUrl, char* out, size_t outSize);

private:
  bool fetchBody(const String& url, String& body, int* httpCode, uint16_t connectMs = 2500, uint16_t readMs = 3000);
  bool parseBody(const String& body, String& outControlPath);
  String extractBaseUrl(const String& fullUrl);
};
