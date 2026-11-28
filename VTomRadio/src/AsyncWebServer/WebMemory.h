#pragma once

#include <stdint.h>
#include <stdlib.h>
#ifdef ESP32
#include <esp_heap_caps.h>
#include <esp32-hal-log.h>
#endif

namespace async_web {
inline uint8_t* allocateBuffer(size_t size) {
#ifdef ESP32
  const uint32_t externalCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
  const uint32_t caps = heap_caps_get_total_size(externalCaps) > 0
    ? externalCaps : MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  auto* buffer = static_cast<uint8_t*>(heap_caps_malloc(size, caps));
  if (!buffer) log_e("Web buffer allocation failed: %u bytes", static_cast<unsigned>(size));
#else
  auto* buffer = static_cast<uint8_t*>(malloc(size));
  if (!buffer) DEBUGF("Web buffer allocation failed: %u bytes\n", static_cast<unsigned>(size));
#endif
  return buffer;
}
}
