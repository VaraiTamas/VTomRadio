// Diagnostics: logs flash erase/write operations that take long. While the SPI flash is erased or written, the cache is
// disabled and both CPU cores stall, so the audio task misses its deadline. Enabled by the --wrap linker flags in platformio.ini.
#include "Arduino.h"
#include "esp_flash.h"
#include "esp_timer.h"

extern "C" {
esp_err_t __real_esp_flash_erase_region(esp_flash_t* chip, uint32_t start, uint32_t len);
esp_err_t __real_esp_flash_write(esp_flash_t* chip, const void* buffer, uint32_t address, uint32_t length);

static void flashTraceReport(const char* op, uint32_t address, uint32_t length, int64_t startUs) {
    const uint32_t ms = static_cast<uint32_t>((esp_timer_get_time() - startUs) / 1000);
    if (ms >= 20) { Serial.printf("##FLASH# %s 0x%06x, %u bytes: %u ms, task '%s'\n", op, (unsigned)address, (unsigned)length, (unsigned)ms, pcTaskGetName(nullptr)); }
}

esp_err_t __wrap_esp_flash_erase_region(esp_flash_t* chip, uint32_t start, uint32_t len) {
    const int64_t startUs = esp_timer_get_time();
    const esp_err_t err = __real_esp_flash_erase_region(chip, start, len);
    flashTraceReport("erase", start, len, startUs);
    return err;
}

esp_err_t __wrap_esp_flash_write(esp_flash_t* chip, const void* buffer, uint32_t address, uint32_t length) {
    const int64_t startUs = esp_timer_get_time();
    const esp_err_t err = __real_esp_flash_write(chip, buffer, address, length);
    flashTraceReport("write", address, length, startUs);
    return err;
}
}
