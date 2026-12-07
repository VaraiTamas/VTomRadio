#include "options.h"
#include "Arduino.h"
#include "timekeeper.h"
#include "config.h"
#include "network.h"
#include "display.h"
#include "inputselect.h"
#include "player.h"
#include "netserver.h"
#include "rtcsupport.h"
#include "../displays/tools/language.h"
#include "../pluginsManager/pluginsManager.h"
#include "weather_open_meteo.h"
#include <Preferences.h>
#if DSP_MODEL == DSP_DUMMY
#    define DUMMYDISPLAY
#endif

#if RTCSUPPORTED
// #define TIME_SYNC_INTERVAL  24*60*60*1000
#else
#endif

// Automatic time zone
static int8_t           s_autoTz = -1;           // -1 = not read from NVS yet
static volatile int32_t s_tzPending = INT32_MIN; // new UTC offset (s) from Open-Meteo, applied in timeTask()
bool autoTzEnabled() {
    if (s_autoTz < 0) {
        Preferences p;
        p.begin("timezone", true);
        s_autoTz = p.getBool("auto", false) ? 1 : 0;
        p.end();
    }
    return s_autoTz == 1;
}
void setAutoTz(bool on) {
    if (autoTzEnabled() == on) return;
    s_autoTz = on ? 1 : 0;
    Preferences p;
    p.begin("timezone", false);
    p.putBool("auto", on);
    p.end();
    if (on) timekeeper.forceWeather = true; // get the offset right away
}
static void applyPendingTz() {
    const int32_t off = s_tzPending;
    if (off == INT32_MIN) return;
    s_tzPending = INT32_MIN;
    if (!autoTzEnabled()) return;
    const int8_t h = off / 3600, m = (off % 3600) / 60;
    if (h == config.store.tzHour && m == config.store.tzMin) return;
    Serial.printf("##AUTOTZ###: UTC offset %ld s -> %d:%02d\n", (long)off, h, abs(m));
    config.setTimezone(h, m);
    config.setTimeConf();
    display.putRequest(CLOCK, 1);
    netserver.requestOnChange(GETTIMEZONE, 0);
}

static uint32_t getTimeSyncIntervalMs() {
#if RTCSUPPORTED
    uint16_t hours = config.store.timeSyncIntervalRTC;
    if (hours == 0) { hours = 1; }
    return static_cast<uint32_t>(hours) * 60UL * 60UL * 1000UL;
#else
    uint16_t minutes = config.store.timeSyncInterval;
    if (minutes == 0) { minutes = 1; }
    return static_cast<uint32_t>(minutes) * 60UL * 1000UL;
#endif
}

static uint32_t getWeatherSyncIntervalMs() {
    uint16_t minutes = config.store.weatherSyncInterval;
    if (minutes == 0) { minutes = 1; }
    return static_cast<uint32_t>(minutes) * 60UL * 1000UL;
}

#define SYNC_STACK_SIZE    1024 * 4
#define SYNC_TASK_CORE     0 // "core_set" 0
#define SYNC_TASK_PRIORITY 3 // "task_prioritas" 3
#define WEATHER_STRING_L   254
/*
#ifdef HEAP_DBG
void printHeapFragmentationInfo(const char* title) {
    size_t freeHeap = heap_caps_get_free_size(MALLOC_CAP_DEFAULT);
    size_t largestBlock = heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT);
    float  fragmentation = 100.0 * (1.0 - ((float)largestBlock / (float)freeHeap));
    Serial.printf("\n****** %s ******\n", title);
    Serial.printf("* Free heap: %u bytes\n", freeHeap);
    Serial.printf("* Largest free block: %u bytes\n", largestBlock);
    Serial.printf("* Fragmentation: %.2f%%\n", fragmentation);
    Serial.printf("*************************************\n\n");
}
#    define HEAP_INFO() printHeapFragmentationInfo(__PRETTY_FUNCTION__)
#else
#    define HEAP_INFO()
#endif
*/
#ifdef HEAP_DBG

#    include <esp_heap_caps.h>
#    include <esp_system.h>

static float calcFragmentation(size_t freeBytes, size_t largestBlock) {
    if (freeBytes == 0) return 0.0f;
    return 100.0f * (1.0f - ((float)largestBlock / (float)freeBytes));
}

void printHeapFragmentationInfo(const char* title) {
    // Default heap
    size_t freeHeapDefault = heap_caps_get_free_size(MALLOC_CAP_DEFAULT);
    size_t largestDefault = heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT);
    float  fragDefault = calcFragmentation(freeHeapDefault, largestDefault);

    // Internal RAM
    size_t freeHeapInternal = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t largestInternal = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    float  fragInternal = calcFragmentation(freeHeapInternal, largestInternal);

    // DMA-képes belső RAM, ha érdekel sprite / kijelző műveleteknél
    size_t freeHeapDma = heap_caps_get_free_size(MALLOC_CAP_DMA);
    size_t largestDma = heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
    float  fragDma = calcFragmentation(freeHeapDma, largestDma);

    // PSRAM
    size_t freeHeapPsram = 0;
    size_t largestPsram = 0;
    float  fragPsram = 0.0f;
    bool   hasPsram = psramFound();

    if (hasPsram) {
        freeHeapPsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        largestPsram = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
        fragPsram = calcFragmentation(freeHeapPsram, largestPsram);
    }

    Serial.printf("\n****** %s ******\n", title);

    Serial.printf("[DEFAULT]\n");
    Serial.printf("* Free heap:          %u bytes\n", (unsigned)freeHeapDefault);
    Serial.printf("* Largest free block: %u bytes\n", (unsigned)largestDefault);
    Serial.printf("* Fragmentation:      %.2f%%\n", fragDefault);

    Serial.printf("\n[INTERNAL]\n");
    Serial.printf("* Free heap:          %u bytes\n", (unsigned)freeHeapInternal);
    Serial.printf("* Largest free block: %u bytes\n", (unsigned)largestInternal);
    Serial.printf("* Fragmentation:      %.2f%%\n", fragInternal);

    Serial.printf("\n[DMA]\n");
    Serial.printf("* Free heap:          %u bytes\n", (unsigned)freeHeapDma);
    Serial.printf("* Largest free block: %u bytes\n", (unsigned)largestDma);
    Serial.printf("* Fragmentation:      %.2f%%\n", fragDma);

    Serial.printf("\n[PSRAM]\n");
    if (hasPsram) {
        Serial.printf("* PSRAM found:        yes\n");
        Serial.printf("* Free PSRAM heap:    %u bytes\n", (unsigned)freeHeapPsram);
        Serial.printf("* Largest free block: %u bytes\n", (unsigned)largestPsram);
        Serial.printf("* Fragmentation:      %.2f%%\n", fragPsram);
        Serial.printf("* ESP.getPsramSize(): %u bytes\n", (unsigned)ESP.getPsramSize());
        Serial.printf("* ESP.getFreePsram(): %u bytes\n", (unsigned)ESP.getFreePsram());
    } else {
        Serial.printf("* PSRAM found:        no\n");
    }

    Serial.printf("\n[ESP API]\n");
    Serial.printf("* ESP.getHeapSize():     %u bytes\n", (unsigned)ESP.getHeapSize());
    Serial.printf("* ESP.getFreeHeap():     %u bytes\n", (unsigned)ESP.getFreeHeap());
    Serial.printf("* ESP.getMaxAllocHeap(): %u bytes\n", (unsigned)ESP.getMaxAllocHeap());

    Serial.printf("*************************************\n\n");
}

#    define HEAP_INFO() printHeapFragmentationInfo(__PRETTY_FUNCTION__)

#else
#    define HEAP_INFO()
#endif

TimeKeeper timekeeper;

void _syncTask(void* pvParameters) {
    if (timekeeper.forceWeather && timekeeper.forceTimeSync) {
        timekeeper.timeTask();
        timekeeper.weatherTask();
    } else if (timekeeper.forceWeather) {
        timekeeper.weatherTask();
    } else if (timekeeper.forceTimeSync) {
        timekeeper.timeTask();
    }
    timekeeper.busy = false;
    vTaskDelete(NULL);
}

TimeKeeper::TimeKeeper() {
    busy = false;
    forceWeather = true;
    forceTimeSync = true;
    _returnPlayerTime = _doAfterTime = 0;
    weatherBuf = NULL;
#if (DSP_MODEL != DSP_DUMMY) && !defined(HIDE_WEATHER)
    weatherBuf = (char*)malloc(sizeof(char) * WEATHER_STRING_L);
    memset(weatherBuf, 0, WEATHER_STRING_L);
#endif
}

bool TimeKeeper::loop0() { // core0 (display)
    if (network.status != CONNECTED && network.status != SDREADY) { return true; }
    uint32_t        currentTime = millis();
    static uint32_t _last05s = 0;
    static uint32_t _last1s = 0;
    static uint32_t _last2s = 0;
    static uint32_t _last5s = 0;
    if (currentTime - _last05s >= 500) { // 0,5 sec
        _last05s = currentTime;
        pm.on_ticker();
    }
#if !RTCSUPPORTED
    // (MB) Without RTC: refresh the clock when the second changes in the system clock,
    // instead of "every ~1000 ms" of this loop (its delays added up and the clock fell behind).
    static time_t _lastSysSec = 0;
    const time_t  sysNow = time(nullptr);
    if (sysNow != _lastSysSec) {
        _lastSysSec = sysNow;
#    if !defined(DUMMYDISPLAY) && !defined(UPCLOCK_CORE1)
        _upClock();
#    endif
    }
    (void)_last1s;
#else
    if (currentTime - _last1s >= 1000) { // 1sec
        _last1s = currentTime;

// #ifndef DUMMYDISPLAY
#if !defined(DUMMYDISPLAY)
#    ifndef UPCLOCK_CORE1
        _upClock();
#    endif
#endif
    }
#endif
    if (currentTime - _last2s >= 2000) { // 2sec
        _last2s = currentTime;
        _upRSSI();
    }
    if (currentTime - _last5s >= 5000) { // 5sec
        _last5s = currentTime;
        HEAP_INFO();
    }

    return true; // just in case
}

bool TimeKeeper::loop1() { // core1 (player)
    uint32_t        currentTime = millis();
    static uint32_t _last1s = 0;
    static uint32_t _last2s = 0;
    static uint32_t _lastStallCheck = 0;
    static uint32_t _stallSince = 0;
    static uint32_t _lastRestart = 0;
    static uint32_t _restartBackoffMs = 5000;
    if (currentTime - _last1s >= 1000) { // 1sec
        _last1s = currentTime;
        //   pm.on_ticker();
#if !defined(DUMMYDISPLAY)
#    ifdef UPCLOCK_CORE1
        _upClock();
#    endif
#endif
        _upScreensaver();
        _upSDPos();
        _returnPlayer();
        _doAfterWait();
    }
    if (currentTime - _last2s >= 2000) { // 2sec
        _last2s = currentTime;
    }
    /*----- by Andrzej Jaroszuk -----*/
    /*----- Megállítja a lejátszást internet rádió módban, ha a lejátszási puffer elfogy. Utána  újraindítja a lejátszást. -----*/
    /*----- Stops playback in internet radio mode when the playback buffer runs out. Then restarts playback. -----*/
    if (currentTime - _lastStallCheck >= 1000) { // 1sec
        _lastStallCheck = currentTime;
        if (config.store.stallWatchdog && player.isRunning() && config.getMode() == PM_WEB && network.status == CONNECTED && !player.lockOutput) {
            uint32_t buf = player.inBufferFilled();
            if (buf == 0) {
                if (_stallSince == 0) { _stallSince = currentTime; }
            } else {
                _stallSince = 0;
                _restartBackoffMs = 5000;
            }

            if (_stallSince > 0 && (currentTime - _stallSince) >= 12000) {
                if (currentTime - _lastRestart >= _restartBackoffMs) {
                    _lastRestart = currentTime;
                    if (_restartBackoffMs < 60000) { _restartBackoffMs = min<uint32_t>(_restartBackoffMs * 2, 60000); }
                    player.sendCommand({PR_STOP, 0});
                    player.sendCommand({PR_RESTART, config.lastStation()});
                    _stallSince = 0;
                }
            }
        } else {
            _stallSince = 0;
            _restartBackoffMs = 5000;
        }
    }
#if defined(DUMMYDISPLAY)
    return true;
#endif
    // Sync weather & time
    static uint32_t lastWeatherTime = 0;
    if (currentTime - lastWeatherTime >= getWeatherSyncIntervalMs()) {
        lastWeatherTime = currentTime;
        forceWeather = true;
    }
    static uint32_t lastTimeTime = 0;
    if (currentTime - lastTimeTime >= getTimeSyncIntervalMs()) {
        lastTimeTime = currentTime;
        forceTimeSync = true;
    }
    if (!busy && (forceWeather || forceTimeSync) && network.status == CONNECTED) {
        busy = true;
        // config.setTimeConf();
        xTaskCreatePinnedToCore(_syncTask, "syncTask", SYNC_STACK_SIZE,
                                NULL,               // Params
                                SYNC_TASK_PRIORITY, // "task_prioritas"
                                NULL,               // Descriptor
                                SYNC_TASK_CORE      // "core_set"
        );
    }

    return true; // just in case
}

void TimeKeeper::waitAndReturnPlayer(uint8_t time_s) {
    _returnPlayerTime = millis() + time_s * 1000;
}

void TimeKeeper::_returnPlayer() {
    if (_returnPlayerTime > 0 && millis() >= _returnPlayerTime) {
        _returnPlayerTime = 0;
        if (display.mode() == STATIONS) {
            if (config.store.directChannelChange) {
                if (config.lastStation() != display.currentPlItem) {
                    display.putRequest(CLOSEPLAYLIST, display.currentPlItem); // STATION listaban vagyunk, akkor a kijelzőn lévő számra váltunk
                } else {
                    display.putRequest(NEWMODE, PLAYER);
                }
            } else {
                display.putRequest(NEWMODE, PLAYER);
            }
        } else if (display.mode() == VOL) { // hangerő
            display.putRequest(NEWMODE, PLAYER);
        } else if (display.mode() == INPUTSELECT) {
            if (config.store.directChannelChange) {
                const uint8_t selected = inputSelect_normalizeSelection(display.inputSelectIndex);
                config.selectInput(static_cast<inputSource_e>(selected));
            }
            display.putRequest(NEWMODE, PLAYER);
        }
    }
}

void TimeKeeper::waitAndDo(uint8_t time_s, void (*callback)()) {
    _doAfterTime = millis() + time_s * 1000;
    _aftercallback = callback;
}
void TimeKeeper::_doAfterWait() {
    if (_doAfterTime > 0 && millis() >= _doAfterTime) {
        _doAfterTime = 0;
        _aftercallback();
    }
}

void TimeKeeper::_upClock() {
#if RTCSUPPORTED
    if (config.isRTCFound()) {
        tm currentTime{};
        rtc.getTime(&currentTime);
        mktime(&currentTime);
        network_set_timeinfo(currentTime);
    }
#else
    // (MB) Take the time from the system clock (crystal, synced by NTP)
    // instead of adding +1 s, which lost seconds between time syncs.
    tm     currentTime{};
    time_t now = time(nullptr);
    localtime_r(&now, &currentTime);
    if (currentTime.tm_year > 100) {
        network_set_timeinfo(currentTime);
    } else {
        // System clock not set yet (no NTP): old behaviour
        network_get_timeinfo_snapshot(&currentTime);
        if (currentTime.tm_year > 100 || network.status == SDREADY) {
            currentTime.tm_sec++;
            mktime(&currentTime);
            network_set_timeinfo(currentTime);
        }
    }
#endif
    if (display.ready()) { display.putRequest(CLOCK); }
}

void TimeKeeper::_upScreensaver() {
    if (!display.ready()) { return; }
    if (config.store.screensaverEnabled && display.mode() == PLAYER && (!player.isRunning() || config.store.volume == 0)) { // "PWR_AMP"
        config.screensaverTicks++;
        if (config.screensaverTicks > config.store.screensaverTimeout + SCREENSAVERSTARTUPDELAY) {
#if PWR_AMP != 255 // "PWR_AMP"
            digitalWrite(PWR_AMP, LOW);
#endif
            if (config.store.screensaverBlank) {
                display.putRequest(NEWMODE, SCREENBLANK);
            } else {
                display.putRequest(NEWMODE, SCREENSAVER);
            }
            config.screensaverTicks = SCREENSAVERSTARTUPDELAY;
        }
    }
    if (config.store.screensaverPlayingEnabled && display.mode() == PLAYER && player.isRunning()) {
        config.screensaverPlayingTicks++;
        if (config.screensaverPlayingTicks > config.store.screensaverPlayingTimeout * 60 + SCREENSAVERSTARTUPDELAY) {
            if (config.store.screensaverPlayingBlank) {
                display.putRequest(NEWMODE, SCREENBLANK);
            } else {
                display.putRequest(NEWMODE, SCREENSAVER);
            }
            config.screensaverPlayingTicks = SCREENSAVERSTARTUPDELAY;
        }
    }
}

#define RSSI_TESZT false
void TimeKeeper::_upRSSI() {
    if (network.status == CONNECTED) {
#if (RSSI_TESZT)
        static int fakeRssi = -100;
        netserver.setRSSI(fakeRssi);
        fakeRssi += 10;
        if (fakeRssi > -10) fakeRssi = -100;
#else
        netserver.setRSSI(WiFi.RSSI());
#endif
        netserver.requestOnChange(NRSSI, 0);
        if (display.ready()) { display.putRequest(DSPRSSI, netserver.getRSSI()); }
    }
#ifdef USE_SD
    if (display.mode() != SDCHANGE) { player.sendCommand({PR_CHECKSD, 0}); }
#endif
    player.sendCommand({PR_VUTONUS, 0});
}

void TimeKeeper::_upSDPos() {
    if (player.isRunning() && (config.getMode() == PM_SDCARD || config.isDlnaMode())) { netserver.requestOnChange(SDPOS, 0); }
}

void TimeKeeper::timeTask() {
    static uint8_t tsFailCnt = 0;
    config.waitConnection();
    applyPendingTz();
    config.ensureTimeConf();
    tm prevTime{};
    network_get_timeinfo_snapshot(&prevTime);
    tm syncedTime{};
    if (getLocalTime(&syncedTime)) {
        tsFailCnt = 0;
        forceTimeSync = false;
        mktime(&syncedTime);

        const bool minuteOrDateChanged = (prevTime.tm_min != syncedTime.tm_min) || (prevTime.tm_hour != syncedTime.tm_hour) || (prevTime.tm_mday != syncedTime.tm_mday) ||
                                         (prevTime.tm_mon != syncedTime.tm_mon) || (prevTime.tm_year != syncedTime.tm_year);

        network_set_timeinfo(syncedTime);
        if (minuteOrDateChanged) {
            display.putRequest(CLOCK, 1);
        } else {
            display.putRequest(CLOCK);
        }
        network.requestTimeSync();
#if RTCSUPPORTED
        if (config.isRTCFound()) { rtc.setTime(&syncedTime); }
#endif
    } else {
        if (tsFailCnt < 4) {
            forceTimeSync = true;
            tsFailCnt++;
        } else {
            forceTimeSync = false;
            tsFailCnt = 0;
        }
    }
}
void TimeKeeper::weatherTask() {
    forceWeather = false;
    if (!weatherBuf || (!config.store.showweather && !autoTzEnabled())) { return; } // automatic time zone needs the request even without weather
    _getWeather();
}

bool _getWeather() {
#if (DSP_MODEL != DSP_DUMMY) && !defined(HIDE_WEATHER)
    static AsyncClient* weatherClient = NULL;
    static const char*  host = "api.open-meteo.com";
    // HTTP/1.0 keeps the response free of chunked transfer encoding; it ends when the server closes the connection.
    static char*  rxBuf = NULL;
    static size_t rxLen = 0;
    constexpr size_t RX_MAX = 2048;
    if (weatherClient) { return false; }
    weatherClient = new AsyncClient();
    if (!weatherClient) { return false; }

    weatherClient->onError(
        [](void* arg, AsyncClient* client, int error) {
            Serial.println("##WEATHER###: connection error");
            weatherClient = NULL;
            delete client;
        },
        NULL);

    weatherClient->onConnect(
        [](void* arg, AsyncClient* client) {
            weatherClient->onError(NULL, NULL);
            free(rxBuf);
            rxBuf = (char*)malloc(RX_MAX);
            rxLen = 0;
            weatherClient->onDisconnect(
                [](void* arg, AsyncClient* c) {
                    weatherClient = NULL;
                    if (rxBuf) {
                        rxBuf[rxLen] = '\0';
                        open_meteo::Reading w;
                        { // automatic time zone: utc_offset_seconds (timezone=auto), applied in timeTask()
                            const char* js = strchr(rxBuf, '{');
                            double      off;
                            if (js && autoTzEnabled() && open_meteo::readNumber(js, "utc_offset_seconds", off) && off > -14 * 3600 - 1 && off < 15 * 3600) {
                                const int32_t o = (int32_t)off;
                                if (o != config.store.tzHour * 3600 + config.store.tzMin * 60) {
                                    s_tzPending = o;
                                    timekeeper.forceTimeSync = true;
                                }
                            }
                        }
                        if (!config.store.showweather) {
                            // time zone only, the weather is not shown
                        } else if (open_meteo::parse(rxBuf, w)) {
                            const int   descIdx = open_meteo::descIndex(w.code);
                            const char* desc = descIdx >= 0 ? LANG::weatherDesc[descIdx] : "?";
                            float       tempf = w.temp;
                            float       tempfl = w.feelsLike;
                            const int   press = w.pressure;
                            const int   hum = w.humidity;
                            const int   wind_deg = w.windDeg;
                            if (strcmp(LANG::weatherUnits, "standard") == 0) {
                                tempf += 273.15f;
                                tempfl += 273.15f;
                            }
                            Serial.printf("##WEATHER###: description: %s, temp:%.1f, pressure:%dhPa, humidity:%d%%, wind: %d\n", desc, tempf, press, hum, (int)(wind_deg / 22.5));
#    ifdef WEATHER_FMT_SHORT
                            sprintf(timekeeper.weatherBuf, LANG::weatherFmt, tempf, press, hum);
#    else
#        if EXT_WEATHER
                            sprintf(timekeeper.weatherBuf, LANG::weatherFmt, desc, tempf, tempfl, press, hum, w.windSpeed, LANG::wind[(int)(wind_deg / 22.5)]);
#        else
                            sprintf(timekeeper.weatherBuf, LANG::weatherFmt, desc, tempf, press, hum);
#        endif
#    endif
                            display.putRequest(NEWWEATHER);
                        } else {
                            Serial.println("##WEATHER###: weather not found !");
                        }
                        free(rxBuf);
                        rxBuf = NULL;
                    }
                    delete c;
                },
                NULL);

            const char* units = "";
            if (strcmp(LANG::weatherUnits, "imperial") == 0) {
                units = "&temperature_unit=fahrenheit&wind_speed_unit=mph";
            } else {
#    ifdef WIND_SPEED_IN_KMH
                units = "&wind_speed_unit=kmh";
#    else
                units = "&wind_speed_unit=ms";
#    endif
            }
            char httpget[400] = {0};
            snprintf(httpget, sizeof(httpget), "GET /v1/forecast?latitude=%s&longitude=%s&current=%s%s&timezone=auto HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n", config.store.weatherlat,
                     config.store.weatherlon, open_meteo::CURRENT_FIELDS, units, host);
            client->write(httpget);

            client->onData(
                [](void* arg, AsyncClient* c, void* data, size_t len) {
                    if (!rxBuf) { return; }
                    if (len > RX_MAX - 1 - rxLen) { len = RX_MAX - 1 - rxLen; }
                    memcpy(rxBuf + rxLen, data, len);
                    rxLen += len;
                },
                NULL); // <-- client->onData
        },
        NULL); // <-- weatherClient->onConnect
    config.waitConnection();
    if (!weatherClient->connect(host, 80)) {
        Serial.println("##WEATHER###: connection failed");
        AsyncClient* client = weatherClient;
        weatherClient = NULL;
        delete client;
    }

    return true;
#endif // if DSP_MODEL != DSP_DUMMY && !defined(HIDE_WEATHER)
    return false;
}

//******************
