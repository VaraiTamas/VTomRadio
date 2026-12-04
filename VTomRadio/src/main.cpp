#include "Arduino.h"
#include "core/clock_tts.h" // "clock_tts"
#include "core/options.h"
#if defined(CONFIG_IDF_TARGET_ESP32S3) && ENC2_BTNR == 20
#include "hal/usb_serial_jtag_ll.h"
#endif
#include "core/config.h"
#include "pluginsManager/pluginsManager.h"
#include "plugins/backlight/backlight.h" // backlight plugin
#include "core/player.h"
#include "core/display.h"
#include "core/network.h"
#include "core/netserver.h"
#include "core/controls.h"
#ifdef USE_BLUETOOTH
#include "core/bluetooth.h"
#endif
// #include "core/mqtt.h"
#include "driver/rtc_io.h"

#include "core/optionschecker.h"
#include "core/timekeeper.h"
#include "core/audiohandlers.h" //"audio_change"
#ifdef USE_DLNA                 // DLNA mod
#    include "dlna/dlna_service.h"
#endif
#if USE_OTA
#    if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
#        include <NetworkUdp.h>
#    else
#        include <WiFiUdp.h>
#    endif
#    include <ArduinoOTA.h>
#endif

extern __attribute__((weak)) void radio_on_setup();

// (MB) TLS (https) buffers are allocated in PSRAM instead of the small internal RAM.
// One https connection needs about 45 KB; in internal RAM this could fail with
// "SSL - Memory allocation failed" and the station did not start.
// If PSRAM is full, internal RAM is used as before.
#include "mbedtls/platform.h"
#include "esp_heap_caps.h"
static void* tlsCalloc(size_t n, size_t size) {
    void* p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
static void tlsFree(void* p) { heap_caps_free(p); }

#if USE_OTA
void setupOTA() {
    if (strlen(config.store.mdnsname) > 0) ArduinoOTA.setHostname(config.store.mdnsname);
#    ifdef OTA_PASS
    ArduinoOTA.setPassword(OTA_PASS);
#    endif
    ArduinoOTA
        .onStart([]() {
            player.beginUpdate();
            player.loop(); // ArduinoOTA.handle() blocks the loop task during the upload, so the stop must be processed here
            display.putRequest(UPDSTATUS, ArduinoOTA.getCommand() == U_FLASH ? UPD_FIRMWARE : UPD_FILESYSTEM); // (MB) update screen
            display.putRequest(NEWMODE, UPDATING);
            Serial.printf("Start OTA updating %s\r\n", ArduinoOTA.getCommand() == U_FLASH ? "firmware" : "filesystem");
        })
        .onEnd([]() {
            Serial.printf("\nEnd OTA update, Rebooting...\r\n");
            ESP.restart();
        })
        .onProgress([](unsigned int progress, unsigned int total) {
            Serial.printf("Progress OTA: %u%%\r", (progress / (total / 100)));
            if (total) { display.putRequest(UPDPROGRESS, (int)((uint64_t)progress * 100 / total)); } // (MB) update screen
        })
        .onError([](ota_error_t error) {
            Serial.printf("Error[%u]: ", error);
            player.endUpdate();
            display.putRequest(UPDSTATUS, UPD_ERROR);
            if (error == OTA_AUTH_ERROR) {
                Serial.printf("Auth Failed\r\n");
            } else if (error == OTA_BEGIN_ERROR) {
                Serial.printf("Begin Failed\r\n");
            } else if (error == OTA_CONNECT_ERROR) {
                Serial.printf("Connect Failed\r\n");
            } else if (error == OTA_RECEIVE_ERROR) {
                Serial.printf("Receive Failed\r\n");
            } else if (error == OTA_END_ERROR) {
                Serial.printf("End Failed\r\n");
            }
        });
    ArduinoOTA.begin();
}
#endif

static TaskHandle_t clockTtsTaskHandle = nullptr;

static void clockTtsTask(void* /*param*/) {
    while (true) {
        clock_tts_loop();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void startClockTtsTask() {
    if (clockTtsTaskHandle != nullptr) return;
#if CONFIG_FREERTOS_UNICORE
    constexpr BaseType_t targetCore = 0;
#else
    constexpr BaseType_t targetCore = 1;
#endif
    xTaskCreatePinnedToCore(clockTtsTask, "clock_tts", 4096, nullptr, 1, &clockTtsTaskHandle, targetCore);
}

static void hideDisplayBacklight() {
#if BRIGHTNESS_PIN != 255
    display.setBrightnessPercent(0);
#endif
}

static void revealDisplayBacklight(bool forceOn) {
#if BRIGHTNESS_PIN != 255
    uint8_t targetBrightness = 0;

    if (forceOn) {
        targetBrightness = config.store.brightness > 0 ? config.store.brightness : 100;
    } else if (config.store.dspon) {
        targetBrightness = config.store.brightness;
    }

    if (targetBrightness == 0) return;

    constexpr uint8_t fadeStep = 2;
    for (uint8_t level = 0; level < targetBrightness;) {
        display.setBrightnessPercent(level);
        delay(12);
        uint8_t nextLevel = level + fadeStep;
        level = nextLevel > targetBrightness ? targetBrightness : nextLevel;
    }
    display.setBrightnessPercent(targetBrightness);
#else
    (void)forceOn;
#endif
}

/*******************************************  SETUP *******************************************/
void setup() {
    mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree); // (MB) TLS buffers in PSRAM, before the first connection
    Serial.begin(115200);
#if defined(CONFIG_IDF_TARGET_ESP32S3) && ENC2_BTNR == 20
    // Release native USB pads for the encoder; native USB is unavailable.
   // usb_serial_jtag_ll_phy_enable_pad(false);
    pinMode(ENC2_BTNR, INPUT);
#endif
    delay(100);

    EEPROM.begin(EEPROM_SIZE);

#if IR_PIN != 255
    irQueue = xQueueCreate(4, sizeof(IRCommand));
    config.loadIR();
    irWakeup(); // Megnézi, hogy jó e a kód, és ha igen, akkor ébreszti a rádiót, ha nem, akkor visszaaltatja.
#endif

#if PWR_AMP != 255 // "PWR_AMP"
    pinMode(PWR_AMP, OUTPUT);
    digitalWrite(PWR_AMP, HIGH);
#endif

#if (POWER_LED != 255) // "POWER_LED"
    pinMode(POWER_LED, OUTPUT);
    digitalWrite(POWER_LED, HIGH);
#endif

#if (BRIGHTNESS_PIN != 255) // backlight plugin
    Serial.printf("Exists? %p\n", &backlightPlugin);
    backlightPluginInit();
#endif

    if (REAL_LEDBUILTIN != 255) pinMode(REAL_LEDBUILTIN, OUTPUT);
    if (radio_on_setup) radio_on_setup();

#if SDC_CS != 255
    // A CS pin-t OUTPUT-ra állítjuk, és HIGH-ra húzzuk, hogy az SD kártya ne legyen aktív ideiglenesen.
    // Ez azért fontos, mert az SD kártya és a TFT kijelző ugyanazt az SPI buszt használja, és ha az SD kártya aktív marad, akkor zavarhatja a TFT működését.
    pinMode(SDC_CS, OUTPUT);
    digitalWrite(SDC_CS, HIGH);
    // Az SD kártyát itt nem inicializáljuk: az SD.begin(..., SPI, ...) a másik (FSPI) perifériára
    // foglalná le a 11/12/13 lábakat, amit a kijelző és az SDSPI (HSPI) is használ.
    // Az SD init az sdman.start()-ban történik az SDSPI-n, a TFT-vel közös zár (spi_t mutex) alatt.
#endif

    pm.init();     // pluginsManager
    pm.on_setup(); // pluginsManager
    config.init();
#ifdef USE_BLUETOOTH
    bluetooth.prepareSourceOutputMode(config.store.btSourceLocalDac);
#endif
    display.init();
    revealDisplayBacklight(false);
    player.init();
#ifdef USE_BLUETOOTH
    bluetooth.begin();
#endif
    network.begin();
    if (network.status != CONNECTED && network.status != SDREADY) {
        netserver.begin();
        initControls();
        display.putRequest(DSP_START);
        while (!display.ready()) { delay(10); }
        revealDisplayBacklight(true);
        return;
    }
    if (SDC_CS != 255) {
        display.putRequest(WAITFORSD, 0);
        Serial.print("##[BOOT]#\tSD search\t");
    }
    config.initPlaylistMode();
#ifdef USE_BLUETOOTH
    if (config.getMode() == PM_BLUETOOTH && !bluetooth.startBridge()) {
        log_e("##[BT]# failed to schedule input bridge");
    }
#endif
    netserver.begin();
    initControls();
    hideDisplayBacklight(); // képernyő kikapcsolása
    display.putRequest(DSP_START);
    while (!display.ready()) { delay(10); }
    revealDisplayBacklight(false); // képernyő visszakapsolás fokozatosan
#if USE_OTA
    setupOTA();
#endif
    if (config.getMode() == PM_SDCARD) player.initHeaders(config.station.url);
    player.lockOutput = false;
    clock_tts_setup();
    startClockTtsTask();
    // Smart Start: only mark the intent to start playback, actual start happens in the loop.
    if (config.isSmartStartEnabled()
#ifdef USE_BLUETOOTH
        && config.getMode() != PM_BLUETOOTH
#endif
    ) {
        config.pendingSmartStart = true; // Mark the intent to start playback on cold boot
    }
    Audio::audio_info_callback = my_audio_info; // "audio_change" audiohandlers.h ban kezelve.
    pm.on_end_setup();
}

/*******************************************  LOOP *******************************************/
void loop() {
    timekeeper.loop1();
#ifdef USE_BLUETOOTH
    bluetooth.loop();
#endif
    network.loop();
    if (network.status == CONNECTED || network.status == SDREADY) {
        player.loop();
#if USE_OTA
        ArduinoOTA.handle();
#endif
    }
#ifdef USE_BLUETOOTH
    else if (config.getMode() == PM_BLUETOOTH || bluetooth.roleTransitionBusy()) {
        player.loop();
    }
#endif
    loopControls();
#ifdef NETSERVER_LOOP1
    netserver.loop();
#endif
// COLD BOOT SMART START:
    if (config.pendingSmartStart) {
        if (network.status == CONNECTED || config.getMode() == PM_SDCARD) {
            static unsigned long netReadyMillis = 0;
            if (netReadyMillis == 0) {
                netReadyMillis = millis();
            }
            // 500mswaiting for the network/amplifier to stabilize:
            if (millis() - netReadyMillis > 500) {
                Serial.println("[SMART_START] Network ready, start playback...");
                player.sendCommand({PR_PLAY, config.lastStation()});
                config.pendingSmartStart = false; // Kikapcsoljuk a zászlót
            }
        }
    }
}
