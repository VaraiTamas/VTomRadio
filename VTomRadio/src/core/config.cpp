#include "options.h"
#include <Wire.h>
#include "config.h"
#include "display.h"
#include "player.h"
#include "network.h"
#include "netserver.h"
#include "controls.h"
#include "timekeeper.h"
#include "rtcsupport.h"
#include "i2c_bus_config.h"
#include "bt_pcm_gain.h"
#include "weather_coord.h"
#include "timezone_rule.h"
#ifdef USE_BLUETOOTH
#include "bluetooth.h"
#endif
#include "../displays/tools/language.h"
#include "driver/rtc_io.h"
#ifdef USE_SD
#    include "sdmanager.h"
#endif
#include <cstddef>
#include <cctype>
#include <algorithm>

#if DSP_MODEL == DSP_DUMMY
#    define DUMMYDISPLAY
#endif

Config config;
#if IR_PIN != 255
QueueHandle_t irQueue = nullptr;
#endif

namespace {

bool equalsIgnoreCase(const char* a, const char* b) {
    if (!a || !b) { return false; }
    while (*a && *b) {
        if (tolower(static_cast<unsigned char>(*a)) != tolower(static_cast<unsigned char>(*b))) { return false; }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

char* trimInPlace(char* s) {
    if (!s) { return s; }
    while (*s && isspace(static_cast<unsigned char>(*s))) { ++s; }
    if (*s == '\0') { return s; }
    char* end = s + strlen(s) - 1;
    while (end > s && isspace(static_cast<unsigned char>(*end))) {
        *end = '\0';
        --end;
    }
    return s;
}

void color565ToRgb(uint16_t color, uint8_t& r, uint8_t& g, uint8_t& b) {
    r = static_cast<uint8_t>(((color >> 11) & 0x1F) * 255 / 31);
    g = static_cast<uint8_t>(((color >> 5) & 0x3F) * 255 / 63);
    b = static_cast<uint8_t>((color & 0x1F) * 255 / 31);
}

uint8_t clampChannel(long value) {
    if (value < 0) { return 0; }
    if (value > 255) { return 255; }
    return static_cast<uint8_t>(value);
}

void parseVersionTriplet(const char* ver, uint8_t& a, uint8_t& b, uint8_t& c) {
    a = 0;
    b = 0;
    c = 0;
    if (!ver || !*ver) { return; }

    char tmp[32];
    strlcpy(tmp, ver, sizeof(tmp));

    char* saveptr = nullptr;
    char* tok = strtok_r(tmp, ".", &saveptr);
    if (!tok) { return; }
    a = clampChannel(strtol(tok, nullptr, 10));

    tok = strtok_r(nullptr, ".", &saveptr);
    if (!tok) { return; }
    b = clampChannel(strtol(tok, nullptr, 10));

    tok = strtok_r(nullptr, ".", &saveptr);
    if (!tok) { return; }
    c = clampChannel(strtol(tok, nullptr, 10));
}

constexpr int8_t kDefaultVolumeCurveDb[21] = {-32, -28, -24, -20, -18, -16, -14, -13, -12, -11, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1, -0};

bool isVolumeCurveInvalid(const config_t& s) {
    bool allMinusOne = true;
    for (size_t i = 0; i < 21; ++i) {
        const int8_t v = s.volumeCurveDb[i];
        if (v != -1) { allMinusOne = false; }
        if (v < -60 || v > 0) { return true; }
    }
    return allMinusOne;
}
} // namespace

void u8fix(char* src) { // Ha az utolsó tőbbájtos karakter (ékezetes) utolsó bájtja hiányzik akkor az elejét levágja.
    if (!src) { return; }
    const size_t len = strlen(src);
    if (len == 0) { return; }
    char last = src[len - 1];
    if ((uint8_t)last >= 0xC2) { src[len - 1] = '\0'; }
}

bool Config::_isFSempty() {
    // Base names without .gz — accepts both compressed and plain uploads
    const char*   reqiredFiles[] = {"dragpl.js", "ir.css",    "irrecord.html", "ir.js",     "logo.svg",          "options.html", "player.html",
                                    "script.js", "style.css", "updform.html",  "theme.css", "theme-editor.html", "volcurve.html", "wifiset.html"
#ifdef USE_BLUETOOTH
                                    , "bt.html"
#endif
    };
    const size_t reqiredFilesSize = sizeof(reqiredFiles) / sizeof(reqiredFiles[0]);
    char          fullpath[32];
    if (LittleFS.exists("/www/settings.html")) { LittleFS.remove("/www/settings.html"); }
    if (LittleFS.exists("/www/update.html")) { LittleFS.remove("/www/update.html"); }
    if (LittleFS.exists("/www/index.html")) { LittleFS.remove("/www/index.html"); }
    if (LittleFS.exists("/www/ir.html")) { LittleFS.remove("/www/ir.html"); }
    if (LittleFS.exists("/www/elogo.png")) { LittleFS.remove("/www/elogo.png"); }
    if (LittleFS.exists("/www/elogo84.png")) { LittleFS.remove("/www/elogo84.png"); }
    for (size_t i = 0; i < reqiredFilesSize; i++) {
        snprintf(fullpath, sizeof(fullpath), "/www/%s", reqiredFiles[i]);
        bool plain = LittleFS.exists(fullpath);
        snprintf(fullpath, sizeof(fullpath), "/www/%s.gz", reqiredFiles[i]);
        bool gz = LittleFS.exists(fullpath);
        if (!plain && !gz) {
            Serial.printf("[FS] Missing: %s(.gz)\n", fullpath);
            return true;
        }
    }
    return false;
}

void Config::init() {
    sdResumePos = 0;
    /*----- I2C init -----*/
#if RTCSUPPORTED || I2C_TOUCH_ENABLED
    Serial.printf("\n[INIT] Initializing I2C (SDA=%d, SCL=%d)...\n", SHARED_I2C_SDA, SHARED_I2C_SCL);
#    if (TS_MODEL == TS_MODEL_FT6X36) && (TS_RST != 255)
    // FT6336U needs a hardware reset before it will respond on I2C
    Serial.printf("[INIT] FT6X36 reset on GPIO %d\n", TS_RST);
    pinMode(TS_RST, OUTPUT);
    digitalWrite(TS_RST, LOW);
    delay(20);
    digitalWrite(TS_RST, HIGH);
    delay(200);
#    endif
    const bool i2cReady = Wire.begin(SHARED_I2C_SDA, SHARED_I2C_SCL, 400000);
    if (!i2cReady) {
        Serial.println("[INIT] ERROR: I2C initialization failed.");
    }
    if (i2cReady) {
        const uint32_t i2cClock = Wire.getClock();
        if (i2cClock != 400000) {
            Serial.printf("[INIT] WARNING: I2C clock is %lu Hz, expected 400000 Hz.\n",
                          static_cast<unsigned long>(i2cClock));
        }
        Serial.printf("[INIT] Scanning I2C @%luHz...\n", static_cast<unsigned long>(i2cClock));
        uint8_t found = 0;
        for (uint8_t addr = 1; addr < 127; addr++) {
            Wire.beginTransmission(addr);
            if (Wire.endTransmission() == 0) {
                Serial.printf("  Found: 0x%02X\n", addr);
                ++found;
            }
        }
        if (found == 0) { Serial.println("[INIT] I2C scan found no devices."); }
        Serial.println("[INIT] I2C scan complete.");
    }
#endif
    // DLNA modplus
#ifdef USE_DLNA
    isBooting = true;
    resumeAfterModeChange = false;
#endif
    // DLNA modplus
    screensaverTicks = 0;
    screensaverPlayingTicks = 0;
    newConfigMode = 0;
    isScreensaver = false;
    memset(tmpBuf, 0, BUFLEN);
#if RTCSUPPORTED
    _rtcFound = false;
    BOOTLOG("RTC begin(SDA=%d,SCL=%d)", RTC_SDA, RTC_SCL);
    if (i2cReady && rtc.init()) {
        BOOTLOG("done");
        _rtcFound = true;
    } else {
        BOOTLOG("[ERROR] - Couldn't find RTC");
    }
#endif
    emptyFS = true;
#if IR_PIN != 255
    irBtnId = -1;
#endif
#if defined(SD_SPIPINS)
#    if !defined(SD_SPIPINS)
    SDSPI.begin();
#    else
    SDSPI.begin(SD_SPIPINS); // SCK, MISO, MOSI, CS
#    endif
#endif
    eepromRead(EEPROM_START, store);

#ifdef USE_DLNA
    if (store.lastPlayedSource == PL_SRC_DLNA) {
        store.playlistSource = PL_SRC_DLNA;
    } else {
        store.playlistSource = PL_SRC_WEB;
    }
#endif
    bootInfo();
    // Versions 10 and 11 are migrated in place: version 11 appended the BT trim, version 12 the
    // time zone rule. Every earlier setting is preserved; the old fixed offset becomes the rule.
    if (store.config_set == 0 && (store.version == 10 || store.version == 11)) {
        if (store.version == 10) { store.btSourceTrimDb = 0; }
        if (!tz_rule::fixedOffset(store.tzHour, store.tzMin, store.tzRule, sizeof(store.tzRule))) {
            strlcpy(store.tzRule, tz_rule::DEFAULT_RULE, sizeof(store.tzRule));
        }
        store.version = CONFIG_VERSION;
        EEPROM.put(EEPROM_START, store);
        if (!EEPROM.commit()) {
            log_e("Failed to persist configuration migration");
        }
    }
    if (store.config_set != 0 || store.version != CONFIG_VERSION) { setDefaults(); }
    if (!tz_rule::valid(store.tzRule)) {
        log_w("Invalid time zone rule; restoring the default");
        saveValue(store.tzRule, tz_rule::DEFAULT_RULE, sizeof(store.tzRule), true, true);
    }
    if (!btpcm::validTrimDb(store.btSourceTrimDb)) {
        log_w("Invalid Bluetooth volume compensation: %d dB; restoring 0 dB",
              static_cast<int>(store.btSourceTrimDb));
        if (!setBtSourceTrimDb(0)) store.btSourceTrimDb = 0;
    }
    if (store.clockFontStyle > CLOCKFONT_STYLE_ANDROIDCLOCK) { saveValue(&store.clockFontStyle, static_cast<uint8_t>(CLOCKFONT_STYLE)); }
    if (store.clockFontStyle != CLOCKFONT_STYLE_DIGI7 && store.clockFontMono) { saveValue(&store.clockFontMono, false); }
    if (store.dateFormat > 5) { saveValue(&store.dateFormat, static_cast<uint8_t>(0)); }
    if (isVolumeCurveInvalid(store)) {
        setDefaultVolumeCurve();
        for (size_t i = 0; i < 21; ++i) { saveValue(&store.volumeCurveDb[i], store.volumeCurveDb[i], false, true); }
        EEPROM.commit();
    }
    BOOTLOG("CONFIG_VERSION\t%d", store.version);

    store.play_mode = store.play_mode & 0b11;
    // DLNA modplus
#ifdef USE_BLUETOOTH
    if (store.play_mode > PM_BLUETOOTH) { store.play_mode = PM_WEB; }
#else
    if (store.play_mode > PM_SDCARD) { store.play_mode = PM_WEB; }
#endif

    if (store.config_set != 0) { setDefaults(); }
    // DLNA modplus
    _initHW();
    if (!LittleFS.begin(false)) {
        Serial.println("##[ERROR]# LittleFS Mount Failed, formatting...");

        LittleFS.format();

        if (!LittleFS.begin()) { Serial.println("##[FATAL]# LittleFS still failed!"); }
    }
    BOOTLOG("LittleFS mounted");
    bool themeLoaded = loadThemeFromFile();
    BOOTLOG("Theme file %s", themeLoaded ? "loaded" : "not found or invalid, using defaults");
    bool curveLoaded = loadVolumeCurveFromFile();
    BOOTLOG("Volume curve file %s", curveLoaded ? "loaded" : "not found or invalid, using EEPROM/defaults");
    emptyFS = _isFSempty();
    if (emptyFS) {
        BOOTLOG("LittleFS is empty!");
    } else {

        Serial.println("---- CHECK ----");
        File f = LittleFS.open("/logo2.png");
        Serial.println(f ? "OPEN OK" : "OPEN FAIL");
        // DEBUG: Fájlok listázása
        File root = LittleFS.open("/");
        File file = root.openNextFile();

        while (file) {
            Serial.print("FILE RAW: [");
            Serial.print(file.name());
            Serial.println("]");
            file = root.openNextFile();
        }
    }

    ssidsCount = 0;
#ifdef USE_SD
    _SDplaylistFS = getMode() == PM_SDCARD ? &sdman : (true ? &LittleFS : _SDplaylistFS);
#else
    _SDplaylistFS = &LittleFS;
#endif
    _bootDone = false;
    setTimeConf();

#ifdef USE_DLNA
    isBooting = false;
#endif
}

void Config::changeMode(int newmode, bool bluetoothTransition) { // DLNA mod
#ifdef USE_BLUETOOTH
    if (bluetooth.roleTransitionBusy() && !bluetoothTransition) {
        log_w("##[BT]# playback mode change refused during role transition");
        return;
    }
    const uint8_t oldMode = getMode();
    if (newmode == -1 && oldMode == PM_BLUETOOTH) newmode = PM_WEB;
    if (newmode == PM_BLUETOOTH || oldMode == PM_BLUETOOTH) {
        if (newmode != PM_BLUETOOTH && newmode != PM_WEB && newmode != PM_SDCARD) {
            log_e("##[BT]# invalid target mode %d", newmode);
            return;
        }
#ifndef USE_SD
        if (newmode == PM_SDCARD) {
            log_e("##[BT]# SD playback is not enabled");
            return;
        }
#else
        if (newmode == PM_SDCARD && (SDC_CS == 255 || (!sdman.ready && !sdman.start()))) {
            log_e("##[BT]# SD playback is unavailable");
            return;
        }
#endif
        if (!bluetoothTransition) {
            const btModuleRole_e role = newmode == PM_BLUETOOTH ? BT_ROLE_SINK : BT_ROLE_SOURCE;
            if (role != bluetooth.moduleRole() || (newmode == PM_BLUETOOTH && oldMode != PM_BLUETOOTH)) {
                if (!bluetooth.requestRole(role, static_cast<int8_t>(newmode))) {
                    log_e("##[BT]# role transition rejected");
                }
                return;
            }
        }
        if (newmode == PM_BLUETOOTH) {
            if (player.isRunning() || player.status() == PLAYING || !player.readyForWebStation()) {
                log_e("##[BT]# refusing input mode before player is idle");
                return;
            }
            saveValue(&store.play_mode, static_cast<uint8_t>(PM_BLUETOOTH));
            display.putRequest(DBITRATE);
            display.putRequest(SHOWVUMETER);
            setStation("Bluetooth");
            display.putRequest(NEWSTATION);
            setTitle("Starting Bluetooth input...");
            netserver.requestOnChange(GETPLAYERMODE, 0);
            netserver.requestOnChange(MODE, 0);
            if (!bluetooth.roleTransitionBusy() && !bluetooth.startBridge()) {
                log_e("##[BT]# input bridge could not start");
            }
            return;
        }
        bluetooth.stopBridge();
        saveValue(&store.play_mode, static_cast<uint8_t>(PM_WEB));
        display.putRequest(DBITRATE);
        display.putRequest(SHOWVUMETER);
    }
#endif
#ifndef USE_BLUETOOTH
    (void)bluetoothTransition;
#endif
#ifdef USE_SD
    // Encoder dupla klikk (paraméter nélküli hívás)
    if (newmode == -1) {
        // DLNA nem választható encoderről
        newmode = (getMode() == PM_SDCARD) ? PM_WEB : PM_SDCARD;
    }

    // 🔒 biztonsági ellenőrzés
    if (newmode < 0 || newmode >= 2) { // 0 --> radio; 1 --> SD; 2 --> DLNA
        Serial.printf("##[ERROR]# changeMode invalid newmode: %d\n", newmode);
        return;
    }

    bool pir = player.isRunning();

    if (SDC_CS == 255 && newmode == PM_SDCARD) { return; }

    if (!bluetoothTransition && (network.status == SOFT_AP || display.mode() == LOST)) {
        saveValue(&store.play_mode, (uint8_t)PM_SDCARD);
        delay(50);
        ESP.restart();
    }

    /* === MÓDOSÍTÁS: A lejátszás MINDIG leáll váltáskor, ha épp futott ===  (SD --> WEB váltás hiba javítása) */
    if (pir) {
        player.sendCommand({PR_STOP, 0});
        delay(50); // Hagyunk időt a decoder tasknak a tisztességes leállásra
    }

    /* === SD only when explicitly requested === */
    if (newmode == PM_SDCARD) {
        if (!sdman.ready) {
            if (!sdman.start()) {
                Serial.println("##[ERROR]# SD Not Found");
                netserver.requestOnChange(GETPLAYERMODE, 0);
                return;
            }
        }
    }

    /* === set mode === */
    store.play_mode = (playMode_e)newmode;
    saveValue(&store.play_mode, (uint8_t)store.play_mode, true, true);

    /* === filesystem binding === */
    if (getMode() == PM_SDCARD) {
        _SDplaylistFS = &sdman;
    } else {
        _SDplaylistFS = &LittleFS; // WEB + DLNA
    }

    /* === SD specific actions === */
    if (getMode() == PM_SDCARD) {
        display.putRequest(NEWMODE, SDCHANGE);
        delay(50);
    } else {
        sdman.stop(); // WEB + DLNA → SD off
    }

    if (!_bootDone) { return; }

    initPlaylistMode();

    if (pir) {
#    ifdef USE_DLNA
        //  uint16_t st = (getMode() == PM_SDCARD) ? store.lastSdStation : (store.playlistSource == PL_SRC_DLNA ? store.lastDlnaStation : store.lastStation);
#    else
        uint16_t st = (getMode() == PM_SDCARD) ? store.lastSdStation : store.lastStation;
        player.sendCommand({PR_PLAY, st});
#    endif
    }

    netserver.resetQueue();
    netserver.requestOnChange(GETINDEX, 0);

    display.resetQueue();
    display.putRequest(NEWMODE, PLAYER);
    display.putRequest(NEWSTATION);
#endif
#if defined(USE_BLUETOOTH) && !defined(USE_SD)
    if (oldMode == PM_BLUETOOTH && newmode == PM_WEB) {
        initPlaylistMode();
        netserver.requestOnChange(GETPLAYERMODE, 0);
        netserver.requestOnChange(GETINDEX, 0);
        display.putRequest(NEWMODE, PLAYER);
        display.putRequest(NEWSTATION);
    }
#endif
#ifdef USE_BLUETOOTH
    // Leaving Bluetooth input: drop the phone's track title, which would
    // otherwise stay on screen next to the (stopped) radio.
    if (oldMode == PM_BLUETOOTH && getMode() != PM_BLUETOOTH && !player.isRunning()) {
        setTitle(LANG::const_PlStopped);
    }
#endif
}

bool Config::selectInput(inputSource_e source) {
#ifdef USE_BLUETOOTH
    if (bluetooth.roleTransitionBusy()) {
        Serial.println("[INPUT] Bluetooth role transition is in progress");
        return false;
    }
#endif
    if (source == INPUT_BLUETOOTH) {
#ifdef USE_BLUETOOTH
        if (getMode() == PM_BLUETOOTH) { return true; }
        if (!bluetooth.requestRole(BT_ROLE_SINK, PM_BLUETOOTH)) {
            Serial.println("[INPUT] Bluetooth role transition rejected");
            return false;
        }
        return true;
#else
        Serial.println("[INPUT] Bluetooth input is not enabled");
        return false;
#endif
    }

    if (source == INPUT_SD) {
#ifndef USE_SD
        Serial.println("[INPUT] SD input is not enabled");
        return false;
#else
        if (getMode() == PM_SDCARD) {
#ifdef USE_DLNA
            if (store.playlistSource != PL_SRC_WEB) {
                store.playlistSource = PL_SRC_WEB;
                saveValue(&store.playlistSource, static_cast<uint8_t>(PL_SRC_WEB));
            }
#endif
            return true;
        }
        const bool resume = player.isRunning();
        changeMode(PM_SDCARD);
        if (getMode() != PM_SDCARD) { return false; }
#ifdef USE_DLNA
        if (store.playlistSource != PL_SRC_WEB) {
            store.playlistSource = PL_SRC_WEB;
            saveValue(&store.playlistSource, static_cast<uint8_t>(PL_SRC_WEB));
        }
#endif
        netserver.requestOnChange(GETPLAYERMODE, 0);
        if (!resume && player.status() == STOPPED) { setTitle(LANG::const_PlStopped); }
        if (resume && !player.sendCommand({PR_PLAY, store.lastSdStation})) {
            Serial.println("[INPUT] Failed to queue SD playback");
            return false;
        }
        return true;
#endif
    }

    if (source != INPUT_WEB && source != INPUT_DLNA) {
        Serial.printf("[INPUT] Invalid input source: %u\n", static_cast<unsigned>(source));
        return false;
    }

#ifdef USE_DLNA
    if (source == INPUT_DLNA && !LittleFS.exists(PLAYLIST_DLNA_PATH)) {
        Serial.println("[INPUT] DLNA playlist is unavailable");
        return false;
    }
    const uint8_t previousSource = store.playlistSource;
    const bool modeChange = getMode() != PM_WEB;
    const bool sourceChange = !modeChange && isDlnaMode() != (source == INPUT_DLNA);
    if (!modeChange && !sourceChange) { return true; }
    const bool resume = player.isRunning();
#else
    if (source == INPUT_DLNA) {
        Serial.println("[INPUT] DLNA support is not enabled");
        return false;
    }
    const bool modeChange = getMode() != PM_WEB;
    const bool sourceChange = false;
    if (!modeChange) { return true; }
    const bool resume = player.isRunning();
#endif

    if (!modeChange && sourceChange && resume) {
        if (!player.sendCommand({PR_STOP, 0})) {
            Serial.println("[INPUT] Failed to stop playback for source change");
            return false;
        }
        delay(50);
    }

#ifdef USE_DLNA
    if (source == INPUT_DLNA) {
        store.playlistSource = PL_SRC_DLNA;
        saveValue(&store.playlistSource, static_cast<uint8_t>(PL_SRC_DLNA));
    } else
#endif
    {
#ifdef USE_DLNA
        if (store.playlistSource != PL_SRC_WEB) {
            store.playlistSource = PL_SRC_WEB;
            saveValue(&store.playlistSource, static_cast<uint8_t>(PL_SRC_WEB));
        }
#endif
    }

    if (modeChange) {
        changeMode(PM_WEB);
        if (getMode() != PM_WEB) {
#ifdef USE_DLNA
            if (store.playlistSource != previousSource) {
                store.playlistSource = previousSource;
                saveValue(&store.playlistSource, previousSource);
            }
#endif
            Serial.println("[INPUT] Failed to switch to web playback mode");
            return false;
        }
    } else {
        initPlaylistMode();
        display.putRequest(NEWSTATION);
        netserver.requestOnChange(GETINDEX, 0);
    }

    netserver.requestOnChange(GETPLAYERMODE, 0);
    if (!resume && player.status() == STOPPED) { setTitle(LANG::const_PlStopped); }
    if (resume && !player.sendCommand({PR_PLAY, lastStation()})) {
        Serial.println("[INPUT] Failed to queue playback after source change");
        return false;
    }
    return true;
}

void Config::initSDPlaylist() {
#ifdef USE_SD
    // bool doIndex = !sdman.exists(INDEX_SD_PATH); // "módosítás"
    // if(doIndex) sdman.indexSDPlaylist();
    //  Mindig legyen indexelés az SD kártyán.
    sdman.indexSDPlaylist();
    if (SDPLFS()->exists(INDEX_SD_PATH)) {
        File index = SDPLFS()->open(INDEX_SD_PATH, "r");
        // if(doIndex){
        lastStation(_randomStation());
        sdResumePos = 0;
        // }
        index.close();
    }
#endif // #ifdef USE_SD
}

bool Config::littlefsCleanup() {
    bool ret = (LittleFS.exists(PLAYLIST_SD_PATH)) || (LittleFS.exists(INDEX_SD_PATH)) || (LittleFS.exists(INDEX_PATH));
    if (LittleFS.exists(PLAYLIST_SD_PATH)) { LittleFS.remove(PLAYLIST_SD_PATH); }
    if (LittleFS.exists(INDEX_SD_PATH)) { LittleFS.remove(INDEX_SD_PATH); }
    if (LittleFS.exists(INDEX_PATH)) { LittleFS.remove(INDEX_PATH); }
    return ret;
}

void Config::waitConnection() {
#if I2S_DOUT == 255
    return;
#endif
    while (!player.connproc) { vTaskDelay(50); }
    vTaskDelay(500);
}

char* Config::ipToStr(IPAddress ip) {
    snprintf(ipBuf, 20, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    return ipBuf;
}

bool Config::prepareForPlaying(uint16_t stationId) {
    setDspOn(1);
    vuRefLevel = 0;
    screensaverTicks = SCREENSAVERSTARTUPDELAY;
    screensaverPlayingTicks = SCREENSAVERSTARTUPDELAY;
    if (getMode() != PM_SDCARD) { display.putRequest(PSTOP); }
    if (!loadStation(stationId)) { return false; }
    setTitle(LANG::const_PlConnect); // inen van a connect felirat a kijelzőn
    station.bitrate = 0;
    setBitrateFormat(BF_UNKNOWN);
    display.putRequest(DBITRATE);
    netserver.requestOnChange(BITRATE, 0);
    display.putRequest(NEWSTATION);
    display.putRequest(NEWMODE, PLAYER);
    netserver.requestOnChange(STATION, 0);
    netserver.requestOnChange(MODE, 0);
    netserver.loop();
    netserver.loop();
    return true;
}

void Config::configPostPlaying(uint16_t stationId) { // DLNA mod
    if (getMode() == PM_SDCARD) {
        saveValue(&store.lastSdStation, stationId);
    }
#ifdef USE_DLNA
    else if (store.playlistSource == PL_SRC_DLNA) {
        saveValue(&store.lastDlnaStation, stationId);
    }
#endif
    else {
        saveValue(&store.lastStation, stationId);
    }

    netserver.requestOnChange(MODE, 0);
    display.putRequest(PSTART);
}

void Config::setSDpos(uint32_t val) {
    if (getMode() == PM_SDCARD) {
        sdResumePos = 0; // ha kézzel állítasz pozíciót, ne legyen régi resume
        if (!player.isRunning()) {
            config.sdResumePos = val - player.sd_min;
        } else {
            player.setAudioFilePosition(val - player.sd_min); // futó lejátszásnál seek webről
        }
    } else if (isDlnaMode() && player.isRunning() && val >= player.sd_min) {
        player.setAudioFilePosition(val - player.sd_min); // DLNA fájl: HTTP Range alapú seek
    }
}

void Config::initPlaylistMode() {
    uint16_t _lastStation = 0;
#ifdef USE_BLUETOOTH
    if (getMode() == PM_BLUETOOTH) {
        setStation("Bluetooth");
        setTitle("Starting Bluetooth input...");
        _bootDone = true;
        return;
    }
#endif

#ifdef USE_SD
    if (getMode() == PM_SDCARD) {
        if (!sdman.start()) {
            changeMode(PM_WEB);
            return;
        }
        initSDPlaylist();
        uint16_t cs = playlistLength();
        _lastStation = store.lastSdStation;
        if (_lastStation == 0 && cs > 0) { _lastStation = _randomStation(); }
    } else
#endif
    {

#ifdef USE_DLNA
        if (store.playlistSource == PL_SRC_DLNA) {

            if (LittleFS.exists(PLAYLIST_DLNA_PATH)) { initDLNAPlaylist(); }

            uint16_t cs = playlistLength();

            // ⬇️ DLNA indexet CSAK innen vesszük
            _lastStation = store.lastDlnaStation;
            if (_lastStation == 0 && cs > 0) { _lastStation = 1; }

        } else
#endif
        {
            initPlaylist();
            uint16_t cs = playlistLength();
            _lastStation = store.lastStation;
            if (_lastStation == 0 && cs > 0) { _lastStation = 1; }
#if defined(ALWAYS_START_FROM_FIRST)
            if (cs > 0) _lastStation = 1;
#endif
        }
    }

    // ⬇️ EGYSZER
    lastStation(_lastStation);
    loadStation(_lastStation);

    _bootDone = true;
}

void Config::_initHW() {
    loadTheme();
#if IR_PIN != 255
    loadIR();
#endif
#if BRIGHTNESS_PIN != 255
    gpio_hold_dis((gpio_num_t)BRIGHTNESS_PIN); // ← add (MB)
    pinMode(BRIGHTNESS_PIN, OUTPUT);
    analogWriteFrequency(BRIGHTNESS_PIN, BRIGHTNESS_PWM_FREQ);
    // Keep backlight off during display controller init to avoid boot flash.
    analogWrite(BRIGHTNESS_PIN, 0);
#endif
}

uint16_t Config::color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void Config::loadTheme() {
    _setDefaultTheme();
}

void Config::_setDefaultTheme() {
    theme.background = color565(COLOR_BACKGROUND);
    theme.meta = color565(COLOR_STATION_NAME);
    theme.metabg = color565(COLOR_STATION_BG);
    theme.metafill = color565(COLOR_STATION_FILL);
    theme.title1 = color565(COLOR_SNG_TITLE_1);
    theme.title2 = color565(COLOR_SNG_TITLE_2);
    theme.digit = color565(COLOR_DIGITS);
    theme.div = color565(COLOR_DIVIDER);
    /*----- WEATHER -----*/
    theme.weather = color565(COLOR_WEATHER);
    /*----- NAMEDAY -----*/
    theme.nameday_label = color565(COLOR_NAMEDAY_LABEL);
    theme.nameday = color565(COLOR_NAMEDAY);
    /*----- CLOCK -----*/
    theme.clock = color565(COLOR_CLOCK);
    theme.clockbg = color565(COLOR_CLOCK_BG);
    theme.seconds = color565(COLOR_SECONDS);
    /*----- DATE & DAY -----*/
    theme.date = color565(COLOR_DATE);
    /*----- FOOTER -----*/
    theme.buffer = color565(COLOR_BUFFER);
    theme.ip = color565(COLOR_IP);
    theme.ip_bg = color565(COLOR_IP_BG);
    theme.ip_border = color565(COLOR_IP_BORDER);
    theme.ch = color565(COLOR_CH);
    theme.ch_bg = color565(COLOR_CH_BG);
    theme.ch_border = color565(COLOR_CH_BORDER);
    /*----- BITRATE WIDGET -----*/
    theme.bitrate = color565(COLOR_BITRATE);
    /*----- VU WIDGET -----*/
    theme.vumax = color565(COLOR_VU_MAX);
    theme.vumid = color565(COLOR_VU_MID);
    theme.vumin = color565(COLOR_VU_MIN);
    theme.vupeak = color565(COLOR_VU_PEAK);
    theme.vulrbox = color565(COLOR_VU_LRBOX);
    theme.vulrtext = color565(COLOR_VU_LRTEXT);
    /*----- PLAYLIST LVGL-----*/
    theme.plheader = color565(COLOR_PL_HEADER);
    theme.headerline = color565(COLOR_PL_HEADER_LINE);
    theme.playlist[0] = color565(COLOR_PLAYLIST_1);
    theme.playlist[1] = color565(COLOR_PLAYLIST_2);
    theme.playlist[2] = color565(COLOR_PLAYLIST_3);
    theme.plcurrent = color565(COLOR_PL_CURRENT);
    theme.plcurrentfill = color565(COLOR_PL_CURRENT_FILL);
    theme.plfooter = color565(COLOR_PL_FOOTER);
    /*----- PRESETS -----*/
    theme.prst_button = color565(COLOR_PRST_BUTTON);
    theme.prst_card = color565(COLOR_PRST_CARD);
    theme.prst_accent = color565(COLOR_PRST_ACCENT);
    theme.prst_fav = color565(COLOR_PRST_FAV);
    theme.prst_fav_inactive = color565(COLOR_PRST_FAV_INACTIVE);
    theme.prst_title1 = color565(COLOR_PRST_TITLE_1);
    theme.prst_title2 = color565(COLOR_PRST_TITLE_2);
    theme.prst_title3 = color565(COLOR_PRST_TITLE_3);
    theme.prst_line = color565(COLOR_PRST_LINE);
    /*----- BT CARDS -----*/
    theme.bt_background = color565(COLOR_BT_BACKGROUND);
    theme.bt_card = color565(COLOR_BT_CARD);
    theme.bt_border = color565(COLOR_BT_BORDER);
    theme.bt_focus = color565(COLOR_BT_FOCUS);
    theme.bt_text = color565(COLOR_BT_TEXT);
    theme.bt_muted = color565(COLOR_BT_MUTED);
    theme.bt_connected = color565(COLOR_BT_CONNECTED);
    theme.bt_icon = color565(COLOR_BT_ICON);
    theme.bt_button = color565(COLOR_BT_BUTTON);
    theme.bt_codec_bg = color565(COLOR_BT_CODEC_BG);
    theme.bt_codec_text = color565(COLOR_BT_CODEC_TEXT);
    /*----- VOLUME WIDGET -----*/
    theme.vol_bg = color565(COLOR_VOL_BG);
    theme.vol_border = color565(COLOR_VOL_BORDER);
    theme.vol_inactive = color565(COLOR_VOL_INACTIVE);
    theme.vol_low = color565(COLOR_VOL_LOW);
    theme.vol_mid = color565(COLOR_VOL_MID);
    theme.vol_high = color565(COLOR_VOL_HIGH);
    theme.vol_icon = color565(COLOR_VOL_ICON);
    /*----- WIFI WIDGET -----*/
    theme.wifi_bg = color565(COLOR_WIFI_BG);
    theme.wifi_border = color565(COLOR_WIFI_BORDER);
    theme.wifi_inactive = color565(COLOR_WIFI_INACTIVE);
    theme.wifi_low = color565(COLOR_WIFI_LOW);
    theme.wifi_low_mid = color565(COLOR_WIFI_LOW_MID);
    theme.wifi_mid = color565(COLOR_WIFI_MID);
    theme.wifi_high = color565(COLOR_WIFI_HIGH);
    /*----- BT WIDGET -----*/
    theme.bt_widget_bg = color565(COLOR_BT_WIDGET_BG);
    theme.bt_widget_inactive = color565(COLOR_BT_WIDGET_INACTIVE);
    theme.bt_widget_active = color565(COLOR_BT_WIDGET_ACTIVE);
}

bool Config::setThemeColorByName(const char* name, uint8_t r, uint8_t g, uint8_t b) {
    if (!name || !*name) { return false; }
    const uint16_t c = color565(r, g, b);

#define SET_THEME_COLOR(_name, _field)   \
    if (equalsIgnoreCase(name, _name)) { \
        theme._field = c;                \
        return true;                     \
    }

    SET_THEME_COLOR("background", background);
    SET_THEME_COLOR("meta", meta);
    SET_THEME_COLOR("station_name", meta);
    SET_THEME_COLOR("metabg", metabg);
    SET_THEME_COLOR("station_bg", metabg);
    SET_THEME_COLOR("metafill", metafill);
    SET_THEME_COLOR("station_fill", metafill);
    SET_THEME_COLOR("title1", title1);
    SET_THEME_COLOR("sng_title_1", title1);
    SET_THEME_COLOR("title2", title2);
    SET_THEME_COLOR("sng_title_2", title2);
    SET_THEME_COLOR("bitrate", bitrate);
    SET_THEME_COLOR("weather", weather);
    SET_THEME_COLOR("digit", digit);
    SET_THEME_COLOR("digits", digit);
    SET_THEME_COLOR("nameday_label", nameday_label);
    SET_THEME_COLOR("nameday", nameday);
    SET_THEME_COLOR("clock", clock);
    SET_THEME_COLOR("clockbg", clockbg);
    SET_THEME_COLOR("clock_bg", clockbg);
    SET_THEME_COLOR("seconds", seconds);
    SET_THEME_COLOR("div", div);
    SET_THEME_COLOR("divider", div);
    SET_THEME_COLOR("date", date);
    SET_THEME_COLOR("vumax", vumax);
    SET_THEME_COLOR("vu_max", vumax);
    SET_THEME_COLOR("vumid", vumid);
    SET_THEME_COLOR("vu_mid", vumid);
    SET_THEME_COLOR("vumin", vumin);
    SET_THEME_COLOR("vu_min", vumin);
    SET_THEME_COLOR("vupeak", vupeak);
    SET_THEME_COLOR("vu_peak", vupeak);
    SET_THEME_COLOR("vulrbox", vulrbox);
    SET_THEME_COLOR("vu_lrbox", vulrbox);
    SET_THEME_COLOR("vulrtext", vulrtext);
    SET_THEME_COLOR("vu_lrtext", vulrtext);
    SET_THEME_COLOR("vol_bg", vol_bg);
    SET_THEME_COLOR("vol_border", vol_border);
    SET_THEME_COLOR("vol_inactive", vol_inactive);
    SET_THEME_COLOR("vol_low", vol_low);
    SET_THEME_COLOR("vol_mid", vol_mid);
    SET_THEME_COLOR("vol_high", vol_high);
    SET_THEME_COLOR("vol_icon", vol_icon);
    SET_THEME_COLOR("wifi_bg", wifi_bg);
    SET_THEME_COLOR("wifi_border", wifi_border);
    SET_THEME_COLOR("wifi_inactive", wifi_inactive);
    SET_THEME_COLOR("wifi_low", wifi_low);
    SET_THEME_COLOR("wifi_low_mid", wifi_low_mid);
    SET_THEME_COLOR("wifi_mid", wifi_mid);
    SET_THEME_COLOR("wifi_high", wifi_high);
    SET_THEME_COLOR("bt_widget_bg", bt_widget_bg);
    SET_THEME_COLOR("bt_widget_inactive", bt_widget_inactive);
    SET_THEME_COLOR("bt_widget_active", bt_widget_active);
    SET_THEME_COLOR("ip_text", ip);
    SET_THEME_COLOR("ip", ip);
    SET_THEME_COLOR("ip_bg", ip_bg);
    SET_THEME_COLOR("ip_border", ip_border);
    SET_THEME_COLOR("ch_text", ch);
    SET_THEME_COLOR("ch", ch);
    SET_THEME_COLOR("ch_bg", ch_bg);
    SET_THEME_COLOR("ch_border", ch_border);
    SET_THEME_COLOR("buffer", buffer);
    SET_THEME_COLOR("pl_current", plcurrent);
    SET_THEME_COLOR("plcurrent", plcurrent);
    SET_THEME_COLOR("pl_header", plheader);
    SET_THEME_COLOR("pl_current_fill", plcurrentfill);
    SET_THEME_COLOR("plcurrentfill", plcurrentfill);
    SET_THEME_COLOR("header_line", headerline);
    SET_THEME_COLOR("prst_button", prst_button);
    SET_THEME_COLOR("prst_card", prst_card);
    SET_THEME_COLOR("prst_accent", prst_accent);
    SET_THEME_COLOR("prst_fav", prst_fav);
    SET_THEME_COLOR("prst_fav_inactive", prst_fav_inactive);
    SET_THEME_COLOR("prst_title1", prst_title1);
    SET_THEME_COLOR("prst_title2", prst_title2);
    SET_THEME_COLOR("prst_title3", prst_title3);
    SET_THEME_COLOR("prst_line", prst_line);
    SET_THEME_COLOR("bt_background", bt_background);
    SET_THEME_COLOR("bt_card", bt_card);
    SET_THEME_COLOR("bt_border", bt_border);
    SET_THEME_COLOR("bt_focus", bt_focus);
    SET_THEME_COLOR("bt_text", bt_text);
    SET_THEME_COLOR("bt_muted", bt_muted);
    SET_THEME_COLOR("bt_connected", bt_connected);
    SET_THEME_COLOR("bt_icon", bt_icon);
    SET_THEME_COLOR("bt_button", bt_button);
    SET_THEME_COLOR("bt_codec_bg", bt_codec_bg);
    SET_THEME_COLOR("bt_codec_text", bt_codec_text);

#undef SET_THEME_COLOR

    if (equalsIgnoreCase(name, "playlist_1") || equalsIgnoreCase(name, "playlist1")) {
        theme.playlist[0] = c;
        return true;
    }
    if (equalsIgnoreCase(name, "playlist_2") || equalsIgnoreCase(name, "playlist2")) {
        theme.playlist[1] = c;
        return true;
    }
    if (equalsIgnoreCase(name, "playlist_3") || equalsIgnoreCase(name, "playlist3")) {
        theme.playlist[2] = c;
        return true;
    }
    if (equalsIgnoreCase(name, "pl_footer")) {
        theme.plfooter = c;
        return true;
    }

    return false;
}

bool Config::getThemeColorByName(const char* name, uint16_t& color) const {
    if (!name || !*name) { return false; }

#define GET_THEME_COLOR(_name, _field)   \
    if (equalsIgnoreCase(name, _name)) { \
        color = theme._field;            \
        return true;                     \
    }

    GET_THEME_COLOR("background", background);
    GET_THEME_COLOR("meta", meta);
    GET_THEME_COLOR("station_name", meta);
    GET_THEME_COLOR("metabg", metabg);
    GET_THEME_COLOR("station_bg", metabg);
    GET_THEME_COLOR("metafill", metafill);
    GET_THEME_COLOR("station_fill", metafill);
    GET_THEME_COLOR("title1", title1);
    GET_THEME_COLOR("sng_title_1", title1);
    GET_THEME_COLOR("title2", title2);
    GET_THEME_COLOR("sng_title_2", title2);
    GET_THEME_COLOR("bitrate", bitrate);
    GET_THEME_COLOR("weather", weather);
    GET_THEME_COLOR("digit", digit);
    GET_THEME_COLOR("digits", digit);
    GET_THEME_COLOR("nameday_label", nameday_label);
    GET_THEME_COLOR("nameday", nameday);
    GET_THEME_COLOR("clock", clock);
    GET_THEME_COLOR("clockbg", clockbg);
    GET_THEME_COLOR("clock_bg", clockbg);
    GET_THEME_COLOR("seconds", seconds);
    GET_THEME_COLOR("div", div);
    GET_THEME_COLOR("divider", div);
    GET_THEME_COLOR("date", date);
    GET_THEME_COLOR("vumax", vumax);
    GET_THEME_COLOR("vu_max", vumax);
    GET_THEME_COLOR("vumid", vumid);
    GET_THEME_COLOR("vu_mid", vumid);
    GET_THEME_COLOR("vumin", vumin);
    GET_THEME_COLOR("vu_min", vumin);
    GET_THEME_COLOR("vupeak", vupeak);
    GET_THEME_COLOR("vu_peak", vupeak);
    GET_THEME_COLOR("vulrbox", vulrbox);
    GET_THEME_COLOR("vu_lrbox", vulrbox);
    GET_THEME_COLOR("vulrtext", vulrtext);
    GET_THEME_COLOR("vu_lrtext", vulrtext);
    GET_THEME_COLOR("vol_bg", vol_bg);
    GET_THEME_COLOR("vol_border", vol_border);
    GET_THEME_COLOR("vol_inactive", vol_inactive);
    GET_THEME_COLOR("vol_low", vol_low);
    GET_THEME_COLOR("vol_mid", vol_mid);
    GET_THEME_COLOR("vol_high", vol_high);
    GET_THEME_COLOR("vol_icon", vol_icon);
    GET_THEME_COLOR("wifi_bg", wifi_bg);
    GET_THEME_COLOR("wifi_border", wifi_border);
    GET_THEME_COLOR("wifi_inactive", wifi_inactive);
    GET_THEME_COLOR("wifi_low", wifi_low);
    GET_THEME_COLOR("wifi_low_mid", wifi_low_mid);
    GET_THEME_COLOR("wifi_mid", wifi_mid);
    GET_THEME_COLOR("wifi_high", wifi_high);
    GET_THEME_COLOR("bt_widget_bg", bt_widget_bg);
    GET_THEME_COLOR("bt_widget_inactive", bt_widget_inactive);
    GET_THEME_COLOR("bt_widget_active", bt_widget_active);
    GET_THEME_COLOR("ip_text", ip);
    GET_THEME_COLOR("ip", ip);
    GET_THEME_COLOR("ip_bg", ip_bg);
    GET_THEME_COLOR("ip_border", ip_border);
    GET_THEME_COLOR("ch_text", ch);
    GET_THEME_COLOR("ch", ch);
    GET_THEME_COLOR("ch_bg", ch_bg);
    GET_THEME_COLOR("ch_border", ch_border);
    GET_THEME_COLOR("buffer", buffer);
    GET_THEME_COLOR("pl_current", plcurrent);
    GET_THEME_COLOR("plcurrent", plcurrent);
    GET_THEME_COLOR("pl_header", plheader);
    GET_THEME_COLOR("pl_current_fill", plcurrentfill);
    GET_THEME_COLOR("plcurrentfill", plcurrentfill);
    GET_THEME_COLOR("header_line", headerline);
    GET_THEME_COLOR("prst_button", prst_button);
    GET_THEME_COLOR("prst_card", prst_card);
    GET_THEME_COLOR("prst_accent", prst_accent);
    GET_THEME_COLOR("prst_fav", prst_fav);
    GET_THEME_COLOR("prst_fav_inactive", prst_fav_inactive);
    GET_THEME_COLOR("prst_title1", prst_title1);
    GET_THEME_COLOR("prst_title2", prst_title2);
    GET_THEME_COLOR("prst_title3", prst_title3);
    GET_THEME_COLOR("prst_line", prst_line);
    GET_THEME_COLOR("bt_background", bt_background);
    GET_THEME_COLOR("bt_card", bt_card);
    GET_THEME_COLOR("bt_border", bt_border);
    GET_THEME_COLOR("bt_focus", bt_focus);
    GET_THEME_COLOR("bt_text", bt_text);
    GET_THEME_COLOR("bt_muted", bt_muted);
    GET_THEME_COLOR("bt_connected", bt_connected);
    GET_THEME_COLOR("bt_icon", bt_icon);
    GET_THEME_COLOR("bt_button", bt_button);
    GET_THEME_COLOR("bt_codec_bg", bt_codec_bg);
    GET_THEME_COLOR("bt_codec_text", bt_codec_text);

#undef GET_THEME_COLOR

    if (equalsIgnoreCase(name, "playlist_1") || equalsIgnoreCase(name, "playlist1")) {
        color = theme.playlist[0];
        return true;
    }
    if (equalsIgnoreCase(name, "playlist_2") || equalsIgnoreCase(name, "playlist2")) {
        color = theme.playlist[1];
        return true;
    }
    if (equalsIgnoreCase(name, "playlist_3") || equalsIgnoreCase(name, "playlist3")) {
        color = theme.playlist[2];
        return true;
    }
    if (equalsIgnoreCase(name, "pl_footer")) {
        color = theme.plfooter;
        return true;
    }

    return false;
}

bool Config::applyThemeCsv(const char* csvData) {
    if (!csvData) { return false; }
    bool        changed = false;
    bool        hasHeaderLine = false;
    bool        hasPlaylist3 = false;
    char        line[160];
    const char* p = csvData;

    while (*p) {
        size_t n = 0;
        while (*p && *p != '\n' && n < sizeof(line) - 1) {
            line[n++] = *p;
            ++p;
        }
        if (*p == '\n') { ++p; }
        line[n] = '\0';
        if (n > 0 && line[n - 1] == '\r') { line[n - 1] = '\0'; }

        char* row = trimInPlace(line);
        if (*row == '\0' || *row == '#') { continue; }

        char* saveptr = nullptr;
        char* name = strtok_r(row, ",", &saveptr);
        char* rs = strtok_r(nullptr, ",", &saveptr);
        char* gs = strtok_r(nullptr, ",", &saveptr);
        char* bs = strtok_r(nullptr, ",", &saveptr);

        if (!name || !rs || !gs || !bs) { continue; }

        name = trimInPlace(name);
        rs = trimInPlace(rs);
        gs = trimInPlace(gs);
        bs = trimInPlace(bs);

        if (equalsIgnoreCase(name, "version")) { continue; }

        char* end = nullptr;
        long  rv = strtol(rs, &end, 10);
        if (end == rs) { continue; }
        long gv = strtol(gs, &end, 10);
        if (end == gs) { continue; }
        long bv = strtol(bs, &end, 10);
        if (end == bs) { continue; }

        if (setThemeColorByName(name, clampChannel(rv), clampChannel(gv), clampChannel(bv))) {
            changed = true;
            if (equalsIgnoreCase(name, "header_line")) { hasHeaderLine = true; }
            if (equalsIgnoreCase(name, "playlist_3") || equalsIgnoreCase(name, "playlist3")) { hasPlaylist3 = true; }
        }
    }

    if (!hasHeaderLine && hasPlaylist3) { theme.headerline = theme.playlist[2]; }
    return changed;
}

bool Config::loadThemeFromFile(const char* path) {
    if (!path || !LittleFS.exists(path)) { return false; }
    File file = LittleFS.open(path, "r");
    if (!file) { return false; }
    String content;
    content.reserve(file.size() + 1);
    while (file.available()) {
        content += file.readStringUntil('\n');
        content += '\n';
    }
    file.close();
    return applyThemeCsv(content.c_str());
}

bool Config::saveThemeToFile() {
    if (!LittleFS.exists("/data")) { LittleFS.mkdir("/data"); }

    File file = LittleFS.open(THEME_PATH, "w");
    if (!file) { return false; }

    uint8_t v1, v2, v3;
    parseVersionTriplet(THEME_CSV_VERSION, v1, v2, v3);
    file.printf("version,%u,%u,%u\n", v1, v2, v3);

    auto writeColor = [&](const char* key, uint16_t color) {
        uint8_t r, g, b;
        color565ToRgb(color, r, g, b);
        file.printf("%s,%u,%u,%u\n", key, r, g, b);
    };

    writeColor("background", theme.background);
    writeColor("meta", theme.meta);
    writeColor("metabg", theme.metabg);
    writeColor("metafill", theme.metafill);
    writeColor("title1", theme.title1);
    writeColor("title2", theme.title2);
    writeColor("bitrate", theme.bitrate);
    writeColor("weather", theme.weather);
    writeColor("digit", theme.digit);
    writeColor("nameday_label", theme.nameday_label);
    writeColor("nameday", theme.nameday);
    writeColor("clock", theme.clock);
    writeColor("clockbg", theme.clockbg);
    writeColor("seconds", theme.seconds);
    writeColor("div", theme.div);
    writeColor("date", theme.date);
    writeColor("vumax", theme.vumax);
    writeColor("vumid", theme.vumid);
    writeColor("vumin", theme.vumin);
    writeColor("vupeak", theme.vupeak);
    writeColor("vulrbox", theme.vulrbox);
    writeColor("vulrtext", theme.vulrtext);
    writeColor("vol_bg", theme.vol_bg);
    writeColor("vol_border", theme.vol_border);
    writeColor("vol_inactive", theme.vol_inactive);
    writeColor("vol_low", theme.vol_low);
    writeColor("vol_mid", theme.vol_mid);
    writeColor("vol_high", theme.vol_high);
    writeColor("vol_icon", theme.vol_icon);
    writeColor("wifi_bg", theme.wifi_bg);
    writeColor("wifi_border", theme.wifi_border);
    writeColor("wifi_inactive", theme.wifi_inactive);
    writeColor("wifi_low", theme.wifi_low);
    writeColor("wifi_low_mid", theme.wifi_low_mid);
    writeColor("wifi_mid", theme.wifi_mid);
    writeColor("wifi_high", theme.wifi_high);
    writeColor("bt_widget_bg", theme.bt_widget_bg);
    writeColor("bt_widget_inactive", theme.bt_widget_inactive);
    writeColor("bt_widget_active", theme.bt_widget_active);
    writeColor("ip", theme.ip);
    writeColor("ip_bg", theme.ip_bg);
    writeColor("ip_border", theme.ip_border);
    writeColor("ch", theme.ch);
    writeColor("ch_bg", theme.ch_bg);
    writeColor("ch_border", theme.ch_border);
    writeColor("buffer", theme.buffer);
    writeColor("pl_current", theme.plcurrent);
    writeColor("pl_header", theme.plheader);
    writeColor("pl_current_fill", theme.plcurrentfill);
    writeColor("header_line", theme.headerline);
    writeColor("playlist_1", theme.playlist[0]);
    writeColor("playlist_2", theme.playlist[1]);
    writeColor("playlist_3", theme.playlist[2]);
    writeColor("pl_footer", theme.plfooter);
    writeColor("prst_button", theme.prst_button);
    writeColor("prst_card", theme.prst_card);
    writeColor("prst_accent", theme.prst_accent);
    writeColor("prst_fav", theme.prst_fav);
    writeColor("prst_fav_inactive", theme.prst_fav_inactive);
    writeColor("prst_title1", theme.prst_title1);
    writeColor("prst_title2", theme.prst_title2);
    writeColor("prst_title3", theme.prst_title3);
    writeColor("prst_line", theme.prst_line);
    writeColor("bt_background", theme.bt_background);
    writeColor("bt_card", theme.bt_card);
    writeColor("bt_border", theme.bt_border);
    writeColor("bt_focus", theme.bt_focus);
    writeColor("bt_text", theme.bt_text);
    writeColor("bt_muted", theme.bt_muted);
    writeColor("bt_connected", theme.bt_connected);
    writeColor("bt_icon", theme.bt_icon);
    writeColor("bt_button", theme.bt_button);
    writeColor("bt_codec_bg", theme.bt_codec_bg);
    writeColor("bt_codec_text", theme.bt_codec_text);

    file.close();
    return true;
}

String Config::themeToJson() const {
    String out = "{";
    bool   first = true;

    auto appendColor = [&](const char* key, uint16_t color) {
        uint8_t r, g, b;
        color565ToRgb(color, r, g, b);
        char colorHex[8];
        snprintf(colorHex, sizeof(colorHex), "#%02X%02X%02X", r, g, b);
        if (!first) { out += ","; }
        first = false;
        out += "\"";
        out += key;
        out += "\":\"";
        out += colorHex;
        out += "\"";
    };

    appendColor("background", theme.background);
    appendColor("meta", theme.meta);
    appendColor("metabg", theme.metabg);
    appendColor("metafill", theme.metafill);
    appendColor("title1", theme.title1);
    appendColor("title2", theme.title2);
    appendColor("bitrate", theme.bitrate);
    appendColor("weather", theme.weather);
    appendColor("digit", theme.digit);
    appendColor("nameday_label", theme.nameday_label);
    appendColor("nameday", theme.nameday);
    appendColor("clock", theme.clock);
    appendColor("clockbg", theme.clockbg);
    appendColor("seconds", theme.seconds);
    appendColor("div", theme.div);
    appendColor("date", theme.date);
    appendColor("vumax", theme.vumax);
    appendColor("vumid", theme.vumid);
    appendColor("vumin", theme.vumin);
    appendColor("vupeak", theme.vupeak);
    appendColor("vulrbox", theme.vulrbox);
    appendColor("vulrtext", theme.vulrtext);
    appendColor("vol_bg", theme.vol_bg);
    appendColor("vol_border", theme.vol_border);
    appendColor("vol_inactive", theme.vol_inactive);
    appendColor("vol_low", theme.vol_low);
    appendColor("vol_mid", theme.vol_mid);
    appendColor("vol_high", theme.vol_high);
    appendColor("vol_icon", theme.vol_icon);
    appendColor("wifi_bg", theme.wifi_bg);
    appendColor("wifi_border", theme.wifi_border);
    appendColor("wifi_inactive", theme.wifi_inactive);
    appendColor("wifi_low", theme.wifi_low);
    appendColor("wifi_low_mid", theme.wifi_low_mid);
    appendColor("wifi_mid", theme.wifi_mid);
    appendColor("wifi_high", theme.wifi_high);
    appendColor("bt_widget_bg", theme.bt_widget_bg);
    appendColor("bt_widget_inactive", theme.bt_widget_inactive);
    appendColor("bt_widget_active", theme.bt_widget_active);
    appendColor("ip", theme.ip);
    appendColor("ip_bg", theme.ip_bg);
    appendColor("ip_border", theme.ip_border);
    appendColor("ch", theme.ch);
    appendColor("ch_bg", theme.ch_bg);
    appendColor("ch_border", theme.ch_border);
    appendColor("buffer", theme.buffer);
    appendColor("pl_current", theme.plcurrent);
    appendColor("pl_header", theme.plheader);
    appendColor("pl_current_fill", theme.plcurrentfill);
    appendColor("header_line", theme.headerline);
    appendColor("playlist_1", theme.playlist[0]);
    appendColor("playlist_2", theme.playlist[1]);
    appendColor("playlist_3", theme.playlist[2]);
    appendColor("pl_footer", theme.plfooter);
    appendColor("prst_button", theme.prst_button);
    appendColor("prst_card", theme.prst_card);
    appendColor("prst_accent", theme.prst_accent);
    appendColor("prst_fav", theme.prst_fav);
    appendColor("prst_fav_inactive", theme.prst_fav_inactive);
    appendColor("prst_title1", theme.prst_title1);
    appendColor("prst_title2", theme.prst_title2);
    appendColor("prst_title3", theme.prst_title3);
    appendColor("prst_line", theme.prst_line);
    appendColor("bt_background", theme.bt_background);
    appendColor("bt_card", theme.bt_card);
    appendColor("bt_border", theme.bt_border);
    appendColor("bt_focus", theme.bt_focus);
    appendColor("bt_text", theme.bt_text);
    appendColor("bt_muted", theme.bt_muted);
    appendColor("bt_connected", theme.bt_connected);
    appendColor("bt_icon", theme.bt_icon);
    appendColor("bt_button", theme.bt_button);
    appendColor("bt_codec_bg", theme.bt_codec_bg);
    appendColor("bt_codec_text", theme.bt_codec_text);

    out += "}";
    return out;
}

void Config::setDefaultVolumeCurve() {
    for (size_t i = 0; i < 21; ++i) { store.volumeCurveDb[i] = kDefaultVolumeCurveDb[i]; }
}

String Config::volumeCurveToCsv() const {
    String out;
    out.reserve(320);
    out += "step,db\n";
    for (int i = 1; i <= 21; ++i) {
        out += String(i);
        out += ",";
        out += String((int)store.volumeCurveDb[i - 1]);
        out += "\n";
    }
    return out;
}

bool Config::saveVolumeCurveToFile(const char* path) {
    if (!path || !*path) { return false; }
    if (!LittleFS.exists("/data")) { LittleFS.mkdir("/data"); }
    File file = LittleFS.open(path, "w");
    if (!file) { return false; }
    file.print(volumeCurveToCsv());
    file.close();
    return true;
}

bool Config::applyVolumeCurveCsv(const char* csvData, String* errorOut) {
    if (errorOut) { *errorOut = ""; }
    if (!csvData) {
        if (errorOut) { *errorOut = "csv data is empty"; }
        return false;
    }

    int8_t parsed[21] = {0};
    bool   seen[21] = {false};
    int    count = 0;
    int    lineNo = 0;
    bool   anyNonMinusOne = false;

    String content(csvData);
    int    start = 0;
    while (start <= content.length()) {
        int end = content.indexOf('\n', start);
        if (end < 0) { end = content.length(); }

        String line = content.substring(start, end);
        start = end + 1;
        ++lineNo;
        line.trim();
        if (!line.length()) { continue; }

        line.replace(";", ",");

        int   step = 0;
        float db = 0.0f;
        if (sscanf(line.c_str(), " %d , %f", &step, &db) != 2) {
            if (line.startsWith("step") || line.startsWith("Step")) { continue; }
            if (errorOut) { *errorOut = "line " + String(lineNo) + ": invalid format, expected step,db"; }
            return false;
        }

        if (step < 1 || step > 21) {
            if (errorOut) { *errorOut = "line " + String(lineNo) + ": step out of range (1..21)"; }
            return false;
        }
        int dbInt = (int)db;
        if (dbInt < -60) dbInt = -60;
        if (dbInt > 0) dbInt = 0;
        if (dbInt != -1) { anyNonMinusOne = true; }

        if (!seen[step - 1]) {
            seen[step - 1] = true;
            ++count;
        }
        parsed[step - 1] = (int8_t)dbInt;
    }

    if (count != 21) {
        if (errorOut) { *errorOut = "missing steps in csv, expected 21 rows"; }
        return false;
    }

    if (!anyNonMinusOne) {
        if (errorOut) { *errorOut = "volume curve cannot be all -1"; }
        return false;
    }

    for (int i = 0; i < 21; ++i) { saveValue(&store.volumeCurveDb[i], parsed[i], false, true); }
    EEPROM.commit();

    float lut[22];
    lut[0] = -60.0f;
    for (int i = 1; i <= 21; ++i) { lut[i] = (float)store.volumeCurveDb[i - 1]; }
    player.setVolumeCurveDbLut(lut, 22);
    netserver.requestOnChange(GETVOLCURVE, 0);
    return true;
}

bool Config::loadVolumeCurveFromFile(const char* path) {
    if (!path || !*path || !LittleFS.exists(path)) { return false; }
    File file = LittleFS.open(path, "r");
    if (!file) { return false; }

    String csv;
    csv.reserve(file.size() + 1);
    while (file.available()) {
        csv += file.readStringUntil('\n');
        csv += '\n';
    }
    file.close();

    String importError;
    if (applyVolumeCurveCsv(csv.c_str(), &importError)) { return true; }

    Serial.printf("[VOLCURVE] Invalid curve file: %s\n", importError.c_str());
    setDefaultVolumeCurve();
    for (size_t i = 0; i < 21; ++i) { saveValue(&store.volumeCurveDb[i], store.volumeCurveDb[i], false, true); }
    EEPROM.commit();
    saveVolumeCurveToFile(path);
    return false;
}

void Config::reset() {
    setDefaults();
    delay(500);
    ESP.restart();
}
void Config::enableScreensaver(bool val) {
    saveValue(&store.screensaverEnabled, val);
    display.putRequest(NEWMODE, PLAYER);
}
void Config::setScreensaverTimeout(uint16_t val) {
    val = constrain(val, 5, 65520);
    saveValue(&store.screensaverTimeout, val);
    display.putRequest(NEWMODE, PLAYER);
}
void Config::setScreensaverBlank(bool val) {
    saveValue(&store.screensaverBlank, val);
    display.putRequest(NEWMODE, PLAYER);
}
void Config::setScreensaverPlayingEnabled(bool val) {
    saveValue(&store.screensaverPlayingEnabled, val);
    display.putRequest(NEWMODE, PLAYER);
}
void Config::setScreensaverPlayingTimeout(uint16_t val) {
    val = constrain(val, 1, 1080);
    config.saveValue(&config.store.screensaverPlayingTimeout, val);
    display.putRequest(NEWMODE, PLAYER);
}
void Config::setScreensaverPlayingBlank(bool val) {
    saveValue(&store.screensaverPlayingBlank, val);
    display.putRequest(NEWMODE, PLAYER);
}
void Config::setSntpOne(const char* val) {
    if (strlen(val) == 0) return;
    saveValue(config.store.sntp1, val, 35);
    setTimeConf();
    timekeeper.forceTimeSync = true;
}
void Config::setShowweather(bool val) {
    config.saveValue(&config.store.showweather, val);
    timekeeper.forceWeather = true;
    display.putRequest(SHOWWEATHER);
}
bool Config::_saveWeatherCoordinate(char* field, const char* val, uint8_t limit) {
    char normalized[sizeof(store.weatherlat)] = {};
    if (!weather_coord::normalize(val, limit, normalized, sizeof(normalized))) {
        log_w("Invalid weather coordinate: %s", val);
        return false;
    }
    saveValue(field, normalized, sizeof(normalized));
    return true;
}
bool Config::setWeatherLat(const char* val) { return _saveWeatherCoordinate(store.weatherlat, val, 90); }
bool Config::setWeatherLon(const char* val) { return _saveWeatherCoordinate(store.weatherlon, val, 180); }
// The web Apply button sends lat and lon and then this command, so refetch even when nothing changed.
void Config::refreshWeather() {
    timekeeper.forceWeather = true;
}

#if IR_PIN != 255
void Config::setIrBtn(int val) {
    irBtnId = val;
    netserver.irRecordEnable = (irBtnId >= 0);
    irBankId = 0;
    netserver.irValsToWs(); // kiküldi a három mentett gombot a webszervernek
    IRCommand ircmd;
    if (val >= 0) {
        ircmd.irBtnId = val;   // a gombhoz tartozó index, -1 a mentéséshez
        ircmd.hasBtnId = true; // mentés engedélyezése
        ircmd.irBankId = 0;    // 0, 1, 2
        ircmd.hasBank = true;  // mentés engedélyezése
        xQueueSend(irQueue, &ircmd, 0);
        Serial.printf("config.cpp--> setIrBtn--> xQueueSend\n");
    } else {
        saveIR(ircodes);
    }
}
#endif

void Config::resetSystem(const char* val, uint8_t clientId) {
    BOOTLOG("***************** RESET SYSTEM *****************");
    if (strcmp(val, "system") == 0) {
        saveValue(&store.smartstart, (uint8_t)1, false);
        saveValue(&store.audioinfo, true, false);
        saveValue(&store.showSsid, true, false);
        saveValue(&store.vumeter, true, false);
        saveValue(&store.vuPeak, true, false);
        saveValue(&store.vuBidirectional, false, false);
        saveValue(&store.softapdelay, (uint8_t)0, false);
        saveValue(&store.watchdog, true);
        saveValue(&store.stallWatchdog, true, false);
        saveValue(&store.nameday, true);
        saveValue(&store.clockTtsEnabled, false, false);
        saveValue(store.clockTtsLanguage, "HU", sizeof(store.clockTtsLanguage), false);
        saveValue(&store.clockTtsIntervalMinutes, static_cast<uint16_t>(15));
        saveValue(&store.clockTtsOnlyWhenNoStream, false, false);
        saveValue(&store.clockTtsQuietHoursEnabled, false, false);
        saveValue(&store.clockTtsQuietFromMinutes, static_cast<uint16_t>(23 * 60), false);
        saveValue(&store.clockTtsQuietToMinutes, static_cast<uint16_t>(7 * 60));
        saveValue(&store.clockFontStyle, static_cast<uint8_t>(CLOCKFONT_STYLE));
        saveValue(&store.clockFontMono, static_cast<bool>(CLOCKFONT_MONO_DEFAULT));
        saveValue(&store.clockAmPmStyle, static_cast<bool>(CLOCK_AM_PM_STYLE_DEFAULT));
        snprintf(store.mdnsname, MDNS_LENGTH, "VTom_Radio-%x", (unsigned int)getChipId());
        saveValue(store.mdnsname, store.mdnsname, MDNS_LENGTH, true, true);
        display.putRequest(NEWMODE, CLEAR);
        display.putRequest(NEWMODE, PLAYER);
        netserver.requestOnChange(GETSYSTEM, clientId);
        return;
    }
    if (strcmp(val, "screen") == 0) {
        saveValue(&store.flipscreen, false, false);
        display.flip();
        saveValue(&store.invertdisplay, false, false);
        display.invert();
        display.flip();
        saveValue(&store.dspon, true, false);
        store.brightness = 100;
        setBrightness(false);
        saveValue(&store.contrast, (uint8_t)55, false);
        display.setContrast();
        saveValue(&store.numplaylist, false);
        saveValue(&store.playlistMovingCursor, false);
        saveValue(&store.directChannelChange, true);
        saveValue(&store.stationsListReturnTime, (uint8_t)3);
        saveValue(&store.screensaverEnabled, false);
        saveValue(&store.screensaverTimeout, (uint16_t)20);
        saveValue(&store.screensaverBlank, false);
        saveValue(&store.screensaverPlayingEnabled, false);
        saveValue(&store.screensaverPlayingTimeout, (uint16_t)5);
        saveValue(&store.screensaverPlayingBlank, false);
        saveValue(&store.fadeEnabled, (uint8_t)FADE_ENABLED, true);
        saveValue(&store.fadeStartDelay, (uint16_t)FADE_START_DELAY, true);
        saveValue(&store.fadeTarget, (uint8_t)FADE_TARGET, true);
        saveValue(&store.fadeStep, (uint8_t)FADE_STEP, true);
        display.putRequest(NEWMODE, CLEAR);
        display.putRequest(NEWMODE, PLAYER);
        netserver.requestOnChange(GETSCREEN, clientId);
        return;
    }
    if (strcmp(val, "timezone") == 0) {
        saveValue(store.tzRule, tz_rule::DEFAULT_RULE, sizeof(store.tzRule), false);
        saveValue(store.sntp1, "hu.pool.ntp.org", 35, false);
        saveValue(store.sntp2, "time.google.com", 35);
        saveValue(&store.timeSyncInterval, (uint16_t)60);
        saveValue(&store.timeSyncIntervalRTC, (uint16_t)24);
        setTimeConf();
        timekeeper.forceTimeSync = true;
        netserver.requestOnChange(GETTIMEZONE, clientId);
        return;
    }
    if (strcmp(val, "weather") == 0) {
        saveValue(&store.showweather, false, false);
        saveValue(store.weatherlat, "46.3873", 10, false);
        saveValue(store.weatherlon, "18.1513", 10, false);
        saveValue(store.weatherkey, "", WEATHERKEY_LENGTH, false);
        saveValue(&store.weatherSyncInterval, (uint16_t)30, false);
        if (!EEPROM.commit()) { log_e("Failed to save weather settings"); }
        // network.trueWeather=false;
        display.putRequest(NEWMODE, CLEAR);
        display.putRequest(NEWMODE, PLAYER);
        display.putRequest(SHOWWEATHER);
        netserver.requestOnChange(GETWEATHER, clientId);
        return;
    }
    if (strcmp(val, "controls") == 0) {
        saveValue(&store.fliptouch, false, false);
        saveValue(&store.dbgtouch, false, false);
#if TS_MODEL == TS_MODEL_FT6X36
        saveValue(&store.xTouchMirroring, false, false);
        saveValue(&store.yTouchMirroring, false, false);
#else
        saveValue(&store.xTouchMirroring, true, false);
        saveValue(&store.yTouchMirroring, true, false);
#endif
        saveValue(&store.skipPlaylistUpDown, false);
        saveValue(&store.encodersIndependent, false);
        setIRTolerance(40);
        netserver.requestOnChange(GETCONTROLS, clientId);
        return;
    }
    if (strcmp(val, "1") == 0) {
        config.reset();
        return;
    }
}

void Config::setDefaults() {
    BOOTLOG("***************** SET DEFAULT *****************");
    store.config_set = 0;
    store.version = CONFIG_VERSION;
    store.volume = 6;
    store.balance = 0;
    store.trebble = 0;
    store.middle = 0;
    store.bass = 0;
    store.lastStation = 0;
    store.countStation = 0;
    store.lastSSID = 0;
    store.audioinfo = true;
    store.smartstart = 1;
    store.tzHour = 1;
    store.tzMin = 0;
    strlcpy(store.tzRule, tz_rule::DEFAULT_RULE, sizeof(store.tzRule));
    store.vumeter = true;
    store.vuBidirectional = false;
    store.softapdelay = 0;
    store.flipscreen = false;
    store.invertdisplay = false;
    store.numplaylist = false;
    store.fliptouch = false;
    store.dbgtouch = false;
    store.dspon = true;
    store.brightness = 100;
    store.contrast = 55;
    strlcpy(store.sntp1, "hu.pool.ntp.org", 35);
    strlcpy(store.sntp2, "time.google.com", 35);
    store.showweather = false;
    strlcpy(store.weatherlat, "46.3873", 10);
    strlcpy(store.weatherlon, "18.1513", 10);
    strlcpy(store.weatherkey, "", WEATHERKEY_LENGTH);
    store.vuPeak = true;
    store.lastSdStation = 0;
    store.lastDlnaStation = 0; // DLNA mod
    store.sdsnuffle = false;
    store.play_mode = 0;
    store.irtlp = 35;
    store.screensaverEnabled = false;
    store.screensaverTimeout = 20;
    store.screensaverBlank = false;
    snprintf(store.mdnsname, MDNS_LENGTH, "radio-%x", (unsigned int)getChipId());
    store.skipPlaylistUpDown = false;
    store.encodersIndependent = false;
    store.screensaverPlayingEnabled = false;
    store.screensaverPlayingTimeout = 5;
    store.screensaverPlayingBlank = false;
    // store.abuff = VS1053_CS == 255 ? 7 : 10;
    store.watchdog = true;
    store.nameday = true;
    store.clockTtsEnabled = false;
    strlcpy(store.clockTtsLanguage, "HU", sizeof(store.clockTtsLanguage));
    store.clockTtsIntervalMinutes = 15;
    store.clockTtsOnlyWhenNoStream = false;
    store.clockTtsQuietHoursEnabled = false;
    store.clockTtsQuietFromMinutes = 23 * 60;
    store.clockTtsQuietToMinutes = 7 * 60;
    store.clockFontStyle = CLOCKFONT_STYLE;
    store.clockFontMono = CLOCKFONT_MONO_DEFAULT;
    store.clockAmPmStyle = CLOCK_AM_PM_STYLE_DEFAULT;
    store.timeSyncInterval = 60;    // min
    store.timeSyncIntervalRTC = 24; // hour
    store.weatherSyncInterval = 30; // min
    store.fadeEnabled = FADE_ENABLED;
    store.fadeStartDelay = FADE_START_DELAY;
    store.fadeTarget = FADE_TARGET;
    store.fadeStep = FADE_STEP;
    store.playlistSource = PL_SRC_WEB;
    store.dateFormat = 0;
    store.playlistMovingCursor = false;
    store.directChannelChange = true;
    store.stationsListReturnTime = 3;
    store.stallWatchdog = true;
    for (size_t i = 0; i < 21; ++i) { store.volumeCurveDb[i] = kDefaultVolumeCurveDb[i]; }
#if TS_MODEL == TS_MODEL_FT6X36
    store.xTouchMirroring = false;
    store.yTouchMirroring = false;
#else
    store.xTouchMirroring = true;
    store.yTouchMirroring = false;
#endif

    store.wifiMinRssi = -80;
    store.btSourceLocalDac = 1;
    store.btAutoConnect = true;
    store.showSsid = true;
    store.btSourceTrimDb = 0;
    memset(store.btAlias, 0, sizeof(store.btAlias));
    eepromWrite(EEPROM_START, store);
}

bool Config::setBtSourceTrimDb(int8_t db) {
    if (!btpcm::validTrimDb(db)) {
        log_w("Invalid Bluetooth volume compensation: %d dB", static_cast<int>(db));
        return false;
    }
    if (store.btSourceTrimDb == db) return true;
    const size_t address = getAddr(&store.btSourceTrimDb);
    EEPROM.put(address, db);
    if (!EEPROM.commit()) {
        EEPROM.put(address, store.btSourceTrimDb);
        log_e("Failed to save Bluetooth volume compensation");
        return false;
    }
    store.btSourceTrimDb = db;
    return true;
}

static_assert(tz_rule::MAX_LEN < sizeof(config_t::tzRule), "time zone rule must fit the stored field");

// A libc a nyári/téli időszámítás váltását a szabályból magától elvégzi.
static void applyTimeZone(const char* rule) {
    setenv("TZ", rule, 1);
    tzset();
}

bool Config::setTimezoneRule(const char* rule) {
    if (!tz_rule::valid(rule)) {
        log_w("Invalid time zone rule: %s", rule ? rule : "(null)");
        return false;
    }
    saveValue(store.tzRule, rule, sizeof(store.tzRule));
    applyTimeZone(store.tzRule);
    return true;
}
// Véletlen lejátszás beállítása.
void Config::setSnuffle(bool sn) {
    saveValue(&store.sdsnuffle, sn);
    // if(store.sdsnuffle) player.next(); //Továbbléptette egy másik fájlra, ezért kivettem.
}

#if IR_PIN != 255
// The first 20 rows keep their original addresses. New rows grow down from the
// end of EEPROM, since a 21st contiguous row would overwrite the main settings.
static constexpr size_t kLegacyIrRows = 20;
static constexpr size_t kIrRowBytes = sizeof(ircodes_t::irVals[0]);
static constexpr size_t irRowAddress(size_t button) {
    return button < kLegacyIrRows ? EEPROM_START_IR + button * kIrRowBytes
                                  : EEPROM_SIZE - (button - kLegacyIrRows + 1) * kIrRowBytes;
}
static_assert(EEPROM_START_IR + kLegacyIrRows * kIrRowBytes <= EEPROM_START);
static_assert(EEPROM_START + sizeof(config_t) <= irRowAddress(IR_BUTTON_COUNT - 1));

void Config::loadIR() {
    for (size_t button = 0; button < IR_BUTTON_COUNT; ++button) {
        auto& banks = ircodes.irVals[button];
        EEPROM.get(irRowAddress(button), banks);
        for (auto& code : banks) {
            if (code == UINT64_MAX) code = 0; // Erased EEPROM is an unassigned button.
        }
    }
}

bool Config::saveIR(const ircodes_t& codes) {
    for (size_t button = 0; button < IR_BUTTON_COUNT; ++button) {
        EEPROM.put(irRowAddress(button), codes.irVals[button]);
    }
    if (!EEPROM.commit()) {
        log_e("Failed to save IR codes to EEPROM");
        return false;
    }
    Serial.println("IR codes saved to EEPROM");
    return true;
}
#endif

void Config::saveVolume() {
    saveValue(&store.volume, store.volume, true, true);
}

uint8_t Config::setVolume(uint8_t val) {
    store.volume = val;
    display.putRequest(DRAWVOL);
    netserver.requestOnChange(VOLUME, 0);
    return store.volume;
}

void Config::setTone(int8_t bass, int8_t middle, int8_t trebble) {
    saveValue(&store.bass, bass, false);
    saveValue(&store.middle, middle, false);
    saveValue(&store.trebble, trebble);
    player.setTone(store.bass, store.middle, store.trebble);
    netserver.requestOnChange(EQUALIZER, 0);
}

void Config::setSmartStartEnabled(bool enabled) {
    saveValue(&store.smartstart, static_cast<uint8_t>(enabled ? 1 : 0));
}

void Config::setVuBidirectional(bool val) {
    saveValue(&store.vuBidirectional, val);
}

void Config::setBalance(int8_t balance) {
    saveValue(&store.balance, balance);
    player.setBalance(store.balance);
    netserver.requestOnChange(BALANCE, 0);
}

uint8_t Config::setLastStation(uint16_t val) {
    // Make "current item" persistent per mode
    if (getMode() == PM_SDCARD) {
        saveValue(&store.lastSdStation, val);
        return store.lastSdStation;
    }
#ifdef USE_DLNA
    if (store.playlistSource == PL_SRC_DLNA) {
        saveValue(&store.lastDlnaStation, val);
        return store.lastDlnaStation;
    }
#endif
    saveValue(&store.lastStation, val);
    return store.lastStation;
}

uint8_t Config::setCountStation(uint16_t val) {
    saveValue(&store.countStation, val);
    return store.countStation;
}

uint8_t Config::setLastSSID(uint8_t val) {
    saveValue(&store.lastSSID, val);
    return store.lastSSID;
}

void Config::setTitle(const char* title) {
    vuRefLevel = 0;
    memset(config.station.title, 0, BUFLEN);
    strlcpy(config.station.title, title, BUFLEN);
    u8fix(config.station.title);
    netserver.requestOnChange(TITLE, 0);
    netserver.loop();
    display.putRequest(NEWTITLE);
}

void Config::setStation(const char* station) {
    memset(config.station.name, 0, BUFLEN);
    strlcpy(config.station.name, station, BUFLEN);
    u8fix(config.station.name);
}

void Config::indexPlaylist() {
    File playlist = LittleFS.open(PLAYLIST_PATH, "r");
    if (!playlist) { return; }
    int  sOvol;
    File index = LittleFS.open(INDEX_PATH, "w");
    while (playlist.available()) {
        uint32_t pos = playlist.position();
        if (parseCSV(playlist.readStringUntil('\n').c_str(), tmpBuf, sizeof(tmpBuf), tmpBuf2, sizeof(tmpBuf2), sOvol)) { index.write((uint8_t*)&pos, 4); }
    }
    index.close();
    playlist.close();
}

// DLNA mod
#ifdef USE_DLNA
void Config::indexDLNAPlaylist() {
    File playlist = LittleFS.open(PLAYLIST_DLNA_PATH, "r");
    if (!playlist) {
        Serial.println("[DLNA][IDX] Cannot open DLNA playlist");
        return;
    }

    File index = LittleFS.open(INDEX_DLNA_PATH, "w");
    if (!index) {
        Serial.println("[DLNA][IDX] Cannot create DLNA index");
        playlist.close();
        return;
    }

    static char lineBuf[512];
    int         sOvol = 0;

    uint32_t lines = 0;
    uint32_t ok = 0;

    while (playlist.available()) {
        uint32_t pos = playlist.position();

        // readBytesUntil nem allokál, stabil
        size_t n = playlist.readBytesUntil('\n', lineBuf, sizeof(lineBuf) - 1);
        lineBuf[n] = 0;

        // CRLF kezelés
        if (n > 0 && lineBuf[n - 1] == '\r') { lineBuf[n - 1] = 0; }

        // üres sor skip
        if (lineBuf[0] == 0) {
            lines++;
            continue;
        }

        // FONTOS: parseCSV kapjon ÍRHATÓ buffert (lineBuf), ne String.c_str()-t
        if (parseCSV(lineBuf, tmpBuf, sizeof(tmpBuf), tmpBuf2, sizeof(tmpBuf2), sOvol)) {
            index.write((uint8_t*)&pos, 4);
            ok++;
        }

        lines++;

        // WDT/Task starvation ellen (DLNA/WiFi közben kellhet)
        if ((lines % 50) == 0) {
            delay(0); // vagy yield();
        }
    }

    index.close();
    playlist.close();

    Serial.printf("[DLNA][IDX] DLNA playlist indexed: %lu/%lu\n", (unsigned long)ok, (unsigned long)lines);
}
#endif

void Config::initPlaylist() {
    // store.countStation = 0;
    if (!LittleFS.exists(INDEX_PATH)) { indexPlaylist(); }

    /*if (LittleFS.exists(INDEX_PATH)) {
      File index = LittleFS.open(INDEX_PATH, "r");
      store.countStation = index.size() / 4;
      index.close();
      saveValue(&store.countStation, store.countStation, true, true);
    }*/
}

#ifdef USE_DLNA // DLNA mod
void Config::initDLNAPlaylist() {
    indexDLNAPlaylist();

    if (LittleFS.exists(INDEX_DLNA_PATH)) {
        File index = LittleFS.open(INDEX_DLNA_PATH, "r");
        if (index) {
            // lastStation(_randomStation());
            index.close();
        }
    }
}
#endif

uint16_t Config::playlistLength() {
    uint16_t out = 0;
    if (SDPLFS()->exists(REAL_INDEX)) {
        File index = SDPLFS()->open(REAL_INDEX, "r");
        out = index.size() / 4;
        index.close();
    }
    return out;
}
bool Config::loadStation(uint16_t ls) {
    int      sOvol;
    uint16_t cs = playlistLength();
    if (cs == 0) {
        memset(station.url, 0, BUFLEN);
        memset(station.name, 0, BUFLEN);
        strncpy(station.name, "VTom Radio", BUFLEN);
        station.ovol = 0;
        return false;
    }
    if (ls > playlistLength()) { ls = 1; }
    File playlist = SDPLFS()->open(REAL_PLAYL, "r");
    File index = SDPLFS()->open(REAL_INDEX, "r");
    index.seek((ls - 1) * 4, SeekSet);
    uint32_t pos;
    index.readBytes((char*)&pos, 4);
    index.close();
    playlist.seek(pos, SeekSet);
    if (parseCSV(playlist.readStringUntil('\n').c_str(), tmpBuf, sizeof(tmpBuf), tmpBuf2, sizeof(tmpBuf2), sOvol)) {
        memset(station.url, 0, BUFLEN);
        memset(station.name, 0, BUFLEN);
        strncpy(station.name, tmpBuf, BUFLEN);
        strncpy(station.url, tmpBuf2, BUFLEN);
        Serial.printf("##PL.LOAD#: #%u pos=%lu name='%s'\n", (unsigned)ls, (unsigned long)pos, station.name);
        station.ovol = sOvol;
        setLastStation(ls);
    }
    playlist.close();
    return true;
}

char* Config::stationByNum(uint16_t num) {
    File playlist = SDPLFS()->open(REAL_PLAYL, "r");
    File index = SDPLFS()->open(REAL_INDEX, "r");
    index.seek((num - 1) * 4, SeekSet);
    uint32_t pos;
    memset(_stationBuf, 0, sizeof(_stationBuf));
    index.readBytes((char*)&pos, 4);
    index.close();
    playlist.seek(pos, SeekSet);
    strncpy(_stationBuf, playlist.readStringUntil('\t').c_str(), sizeof(_stationBuf));
    playlist.close();
    return _stationBuf;
}

void Config::escapeQuotes(const char* input, char* output, size_t maxLen) {
    size_t j = 0;
    for (size_t i = 0; input[i] != '\0' && j < maxLen - 1; ++i) {
        if (input[i] == '"' && j < maxLen - 2) {
            output[j++] = '\\';
            output[j++] = '"';
        } else {
            output[j++] = input[i];
        }
    }
    output[j] = '\0';
}

bool Config::parseCSV(const char* line, char* name, size_t nameSize, char* url, size_t urlSize, int& ovol) {
    char*       tmpe;
    const char* cursor = line;
    char        buf[5];
    if (!line || !name || !url || nameSize == 0 || urlSize == 0) { return false; }
    tmpe = strstr(cursor, "\t");
    if (tmpe == NULL) { return false; }
    size_t nameLen = static_cast<size_t>(tmpe - cursor);
    size_t nameCopyLen = (nameLen < (nameSize - 1)) ? nameLen : (nameSize - 1);
    memcpy(name, cursor, nameCopyLen);
    name[nameCopyLen] = '\0';
    if (strlen(name) == 0) { return false; }
    cursor = tmpe + 1;
    tmpe = strstr(cursor, "\t");
    if (tmpe == NULL) { return false; }
    size_t urlLen = static_cast<size_t>(tmpe - cursor);
    size_t urlCopyLen = (urlLen < (urlSize - 1)) ? urlLen : (urlSize - 1);
    memcpy(url, cursor, urlCopyLen);
    url[urlCopyLen] = '\0';
    if (strlen(url) == 0) { return false; }
    cursor = tmpe + 1;
    if (strlen(cursor) == 0) { return false; }
    strlcpy(buf, cursor, sizeof(buf));
    ovol = atoi(buf);
    return true;
}

bool Config::parseJSON(const char* line, char* name, size_t nameSize, char* url, size_t urlSize, int& ovol) {
    char *      tmps, *tmpe;
    const char* cursor = line;
    char        port[8], host[246], file[254];
    if (!line || !name || !url || nameSize == 0 || urlSize == 0) { return false; }
    tmps = strstr(cursor, "\":\"");
    if (tmps == NULL) { return false; }
    tmpe = strstr(tmps, "\",\"");
    if (tmpe == NULL) { return false; }
    size_t nameLen = static_cast<size_t>(tmpe - (tmps + 3));
    size_t nameCopyLen = (nameLen < (nameSize - 1)) ? nameLen : (nameSize - 1);
    memcpy(name, tmps + 3, nameCopyLen);
    name[nameCopyLen] = '\0';
    if (strlen(name) == 0) { return false; }
    cursor = tmpe + 3;
    tmps = strstr(cursor, "\":\"");
    if (tmps == NULL) { return false; }
    tmpe = strstr(tmps, "\",\"");
    if (tmpe == NULL) { return false; }
    size_t hostLen = static_cast<size_t>(tmpe - (tmps + 3));
    size_t hostCopyLen = (hostLen < (sizeof(host) - 1)) ? hostLen : (sizeof(host) - 1);
    memcpy(host, tmps + 3, hostCopyLen);
    host[hostCopyLen] = '\0';
    if (strlen(host) == 0) { return false; }
    if (strstr(host, "http://") == NULL && strstr(host, "https://") == NULL) {
        sprintf(file, "http://%s", host);
        strlcpy(host, file, sizeof(host));
    }
    cursor = tmpe + 3;
    tmps = strstr(cursor, "\":\"");
    if (tmps == NULL) { return false; }
    tmpe = strstr(tmps, "\",\"");
    if (tmpe == NULL) { return false; }
    size_t fileLen = static_cast<size_t>(tmpe - (tmps + 3));
    size_t fileCopyLen = (fileLen < (sizeof(file) - 1)) ? fileLen : (sizeof(file) - 1);
    memcpy(file, tmps + 3, fileCopyLen);
    file[fileCopyLen] = '\0';
    cursor = tmpe + 3;
    tmps = strstr(cursor, "\":\"");
    if (tmps == NULL) { return false; }
    tmpe = strstr(tmps, "\",\"");
    if (tmpe == NULL) { return false; }
    size_t portLen = static_cast<size_t>(tmpe - (tmps + 3));
    size_t portCopyLen = (portLen < (sizeof(port) - 1)) ? portLen : (sizeof(port) - 1);
    memcpy(port, tmps + 3, portCopyLen);
    port[portCopyLen] = '\0';
    int p = atoi(port);
    if (p > 0) {
        snprintf(url, urlSize, "%s:%d%s", host, p, file);
    } else {
        snprintf(url, urlSize, "%s%s", host, file);
    }
    cursor = tmpe + 3;
    tmps = strstr(cursor, "\":\"");
    if (tmps == NULL) { return false; }
    tmpe = strstr(tmps, "\"}");
    if (tmpe == NULL) { return false; }
    portLen = static_cast<size_t>(tmpe - (tmps + 3));
    portCopyLen = (portLen < (sizeof(port) - 1)) ? portLen : (sizeof(port) - 1);
    memcpy(port, tmps + 3, portCopyLen);
    port[portCopyLen] = '\0';
    ovol = atoi(port);
    return true;
}

bool Config::parseWsCommand(const char* line, char* cmd, char* val, uint8_t cSize) {
    char* tmpe;
    if (!line || !cmd || !val || cSize == 0) { return false; }
    tmpe = strstr(line, "=");
    if (tmpe == NULL) { return false; }
    memset(cmd, 0, cSize);
    size_t cmdLen = static_cast<size_t>(tmpe - line);
    size_t cmdCopyLen = (cmdLen < static_cast<size_t>(cSize - 1)) ? cmdLen : static_cast<size_t>(cSize - 1);
    memcpy(cmd, line, cmdCopyLen);
    cmd[cmdCopyLen] = '\0';
    // if (strlen(tmpe + 1) == 0) return false;
    memset(val, 0, cSize);
    strlcpy(val, tmpe + 1, cSize);
    return true;
}

bool Config::parseSsid(const char* line, char* ssid, char* pass) {
    if (!line || !ssid || !pass) { return false; }

    memset(ssid, 0, 30);
    memset(pass, 0, 40);

    const char* tmpe = strstr(line, "\t");
    if (tmpe != NULL) {
        uint16_t pos = tmpe - line;
        size_t ssidCopyLen = (static_cast<size_t>(pos) < static_cast<size_t>(29)) ? static_cast<size_t>(pos) : static_cast<size_t>(29);
        memcpy(ssid, line, ssidCopyLen);
        ssid[ssidCopyLen] = '\0';
        strlcpy(pass, tmpe + 1, 40);
    } else {
        strlcpy(ssid, line, 30);
        pass[0] = '\0';
    }

    // Trim trailing whitespace, \r, \n, tab from pass
    size_t plen = strlen(pass);
    while (plen > 0 && (pass[plen - 1] == '\r' || pass[plen - 1] == '\n' || pass[plen - 1] == ' ' || pass[plen - 1] == '\t')) {
        pass[--plen] = '\0';
    }

    // Trim trailing whitespace, \r, \n, tab from ssid
    size_t slen = strlen(ssid);
    while (slen > 0 && (ssid[slen - 1] == '\r' || ssid[slen - 1] == '\n' || ssid[slen - 1] == ' ' || ssid[slen - 1] == '\t')) {
        ssid[--slen] = '\0';
    }

    // Trim leading whitespace from ssid
    char* start = ssid;
    while (*start == ' ' || *start == '\t') {
        start++;
    }
    if (start != ssid) {
        memmove(ssid, start, strlen(start) + 1);
    }

    return strlen(ssid) > 0;
}

bool Config::saveWifiCredentials(const char* post) {
    if (!LittleFS.exists("/data")) { LittleFS.mkdir("/data"); }
    File file = LittleFS.open(SSIDS_PATH, "w");
    if (!file) {
        Serial.printf("[WIFI] saveWifiCredentials: cannot open %s for write\n", SSIDS_PATH);
        return false;
    } else {
        file.println(post);
        file.flush();
        file.close();
        saveValue(&store.lastSSID, (uint8_t)1);
        delay(500);
        ESP.restart();
        return true;
    }
}

bool Config::saveWifi() {
    if (!LittleFS.exists("/data")) { LittleFS.mkdir("/data"); }
    if (!LittleFS.exists(TMP_PATH)) { return false; }
    LittleFS.remove(SSIDS_PATH);
    LittleFS.rename(TMP_PATH, SSIDS_PATH);
    ESP.restart();
    return true;
}

// Az SNTP csak IP-címet kap, így soha nincs függő DNS-lekérdezése. Az Arduino core 3.3.7
// hostByName()-ja TCPIP-zár nélkül törli a DNS-cache-t, és egy függő SNTP-lekérdezés
// callbackje assertet okoz (espressif/arduino-esp32#13055).
static constexpr uint32_t SNTP_RESOLVE_INTERVAL_MS = 6UL * 3600UL * 1000UL;
static bool     sntpReady = false;
static uint32_t sntpResolvedAt = 0;

static bool resolveSntpHost(const char* host, char* out, size_t len) {
    IPAddress ip;
    if (!ip.fromString(host)) {
        if (WiFi.status() != WL_CONNECTED || !WiFi.hostByName(host, ip)) return false;
    }
    strlcpy(out, ip.toString().c_str(), len);
    return true;
}

void Config::setTimeConf() {
    applyTimeZone(store.tzRule); // hálózat és NTP nélkül (RTC-vel) is érvényes legyen az időzóna
    if (strlen(store.sntp1) == 0) return;

    // Az lwIP csak a mutatót tárolja, ezért statikus, váltogatott pufferek kellenek.
    static char addr[2][2][48];
    static uint8_t active = 0;
    const uint8_t next = active ^ 1;
    const char* hosts[2] = {store.sntp1, store.sntp2};
    const char* servers[2] = {nullptr, nullptr};
    uint8_t count = 0;
    for (const char* host : hosts) {
        if (host[0] == '\0') continue;
        if (resolveSntpHost(host, addr[next][count], sizeof(addr[next][count]))) {
            servers[count] = addr[next][count];
            count++;
        }
    }

    if (count == 0) return;
    configTzTime(store.tzRule, servers[0], servers[1]);
    active = next;
    sntpReady = true;
    sntpResolvedAt = millis();
}

void Config::ensureTimeConf() {
    if (sntpReady && millis() - sntpResolvedAt < SNTP_RESOLVE_INTERVAL_MS) return;
    setTimeConf();
}

bool Config::initNetwork() {
    ssidsCount = 0;
    File file = LittleFS.open(SSIDS_PATH, "r");
    if (!file || file.isDirectory()) { return false; }
    char    ssidval[30], passval[40];
    uint8_t c = 0;
    while (file.available() && c < 5) {
        String line = file.readStringUntil('\n');
        while (line.length() > 0 && (line[line.length() - 1] == '\r' || line[line.length() - 1] == '\n')) {
            line.remove(line.length() - 1);
        }
        if (parseSsid(line.c_str(), ssidval, passval)) {
            strlcpy(ssids[c].ssid, ssidval, 30);
            strlcpy(ssids[c].password, passval, 40);
            ssidsCount++;
            c++;
        }
    }
    file.close();
    return ssidsCount > 0;
}

void Config::setBrightness(bool dosave) {
    if (!store.dspon && dosave) { display.wakeup(); }
    display.setBrightnessPercent(store.brightness);
    if (!store.dspon) { store.dspon = true; }
    if (dosave) {
        saveValue(&store.brightness, store.brightness, false, true);
        saveValue(&store.dspon, store.dspon, true, true);
    }
}

void Config::setDspOn(bool dspon, bool saveval) {
    if (saveval) {
        store.dspon = dspon;
        saveValue(&store.dspon, store.dspon, true, true);
    }
    if (!dspon) {
#if BRIGHTNESS_PIN != 255
        analogWrite(BRIGHTNESS_PIN, 0);
#endif
        display.deepsleep();
    } else {
        display.wakeup();
#if BRIGHTNESS_PIN != 255
        analogWrite(BRIGHTNESS_PIN, map(store.brightness, 0, 100, 0, 255));
#endif
    }
}

void Config::doSleep() {
    if (BRIGHTNESS_PIN != 255) { analogWrite(BRIGHTNESS_PIN, 0); }
    display.deepsleep(true); // wait: the display task sends the command
    uint64_t mask = 0;

#if WAKE_PIN1 >= 0 && WAKE_PIN1 < 64
    if (rtc_gpio_is_valid_gpio((gpio_num_t)WAKE_PIN1)) {
        rtc_gpio_pullup_en((gpio_num_t)WAKE_PIN1);
        rtc_gpio_pulldown_dis((gpio_num_t)WAKE_PIN1);
        mask |= (1ULL << WAKE_PIN1);
    }
#endif

// CSAK akkor engedjük a WAKE_PIN2-t, ha ESP32-S3-on vagyunk, mert ott van ANY_LOW!
#if WAKE_PIN2 >= 0 && WAKE_PIN2 < 64 && defined(CONFIG_IDF_TARGET_ESP32S3)
    if (rtc_gpio_is_valid_gpio((gpio_num_t)WAKE_PIN2)) {
        rtc_gpio_pullup_en((gpio_num_t)WAKE_PIN2);
        rtc_gpio_pulldown_dis((gpio_num_t)WAKE_PIN2);
        mask |= (1ULL << WAKE_PIN2);
    }
#endif

    if (mask != 0) { esp_sleep_enable_ext1_wakeup(mask, EXT1_MODE); }
    esp_sleep_enable_timer_wakeup(config.sleepfor * 60ULL * 1000000ULL);
    esp_deep_sleep_start();
}

void Config::doSleepW() {
    analogWrite(BRIGHTNESS_PIN, 0);
    pinMode(BRIGHTNESS_PIN, OUTPUT);
    digitalWrite(BRIGHTNESS_PIN, LOW);
    gpio_hold_en((gpio_num_t)BRIGHTNESS_PIN);
    gpio_deep_sleep_hold_en();
    display.deepsleep(true); // wait: the display task sends the command

    uint64_t mask = 0;

#if WAKE_PIN1 >= 0 && WAKE_PIN1 < 64
    if (rtc_gpio_is_valid_gpio((gpio_num_t)WAKE_PIN1)) {
        rtc_gpio_pullup_en((gpio_num_t)WAKE_PIN1);
        rtc_gpio_pulldown_dis((gpio_num_t)WAKE_PIN1);
        mask |= (1ULL << WAKE_PIN1);
    }
#endif

// Ugyanaz a védelem ide is az S3 chiphez:
#if WAKE_PIN2 >= 0 && WAKE_PIN2 < 64 && defined(CONFIG_IDF_TARGET_ESP32S3)
    if (rtc_gpio_is_valid_gpio((gpio_num_t)WAKE_PIN2)) {
        rtc_gpio_pullup_en((gpio_num_t)WAKE_PIN2);
        rtc_gpio_pulldown_dis((gpio_num_t)WAKE_PIN2);
        mask |= (1ULL << WAKE_PIN2);
    }
#endif

    delay(200);
    if (mask != 0) { esp_sleep_enable_ext1_wakeup(mask, EXT1_MODE); }
    esp_deep_sleep_start();
}
void Config::sleepForAfter(uint16_t sf, uint16_t sa) {
    sleepfor = sf;
    if (sa > 0) {
        timekeeper.waitAndDo(sa * 60, doSleep);
    } else {
        doSleep();
    }
}

/*----- number to formated string -----*/
const char* fmtThousands(uint32_t v) {
    static char buf[16];
    char        tmp[16];
    sprintf(tmp, "%lu", v);

    int len = strlen(tmp);
    int pos = len % 3;
    int j = 0;

    for (int i = 0; i < len; i++) {
        if (i && (i % 3) == pos) buf[j++] = ' ';
        buf[j++] = tmp[i];
    }
    buf[j] = 0;

    return buf;
}

void Config::bootInfo() {
    BOOTLOG("************************************************");
    BOOTLOG("*            VTom Radio v%s                    *", FW_VERSION);
    BOOTLOG("************************************************");
    BOOTLOG("------------------------------------------------");
    BOOTLOG("arduino:\t%d", ARDUINO);
    BOOTLOG("compiler:\t%s", __VERSION__);
    BOOTLOG("esp32core:\t%d.%d.%d", ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH);
    uint32_t chipId = 0;
    for (int i = 0; i < 17; i = i + 8) { chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i; }
    BOOTLOG("chip:\t\tmodel: %s | rev: %d | id: %lu | cores: %d | psram: %lu", ESP.getChipModel(), ESP.getChipRevision(), chipId, ESP.getChipCores(), ESP.getPsramSize());
    BOOTLOG("display:\t%d", DSP_MODEL);
    BOOTLOG("audio:\t\t%s (%d, %d, %d, mclk:%d)", "I2S", I2S_DOUT, I2S_BCLK, I2S_LRC, I2S_MCLK);
    BOOTLOG("audioinfo:\t%s", store.audioinfo ? "true" : "false");
    BOOTLOG("smartstart:\t%d", store.smartstart);
    BOOTLOG("vumeter:\t%s", store.vumeter ? "true" : "false");
    BOOTLOG("softapdelay:\t%d", store.softapdelay);
    BOOTLOG("flipscreen:\t%s", store.flipscreen ? "true" : "false");
    BOOTLOG("invertdisplay:\t%s", store.invertdisplay ? "true" : "false");
    BOOTLOG("showweather:\t%s", store.showweather ? "true" : "false");
    BOOTLOG("buttons:\tleft=%d, center=%d, right=%d, up=%d, down=%d, mode=%d, pullup=%s", BTN_LEFT, BTN_CENTER, BTN_RIGHT, BTN_UP, BTN_DOWN, BTN_MODE, BTN_INTERNALPULLUP ? "true" : "false");
    BOOTLOG("encoders:\tl1=%d, b1=%d, r1=%d, pullup=%s, l2=%d, b2=%d, r2=%d, pullup=%s", ENC_BTNL, ENC_BTNB, ENC_BTNR, ENC_INTERNALPULLUP ? "true" : "false", ENC2_BTNL, ENC2_BTNB, ENC2_BTNR,
            ENC2_INTERNALPULLUP ? "true" : "false");
    BOOTLOG("ir:\t\t%d", IR_PIN);
    if (SDC_CS != 255) { BOOTLOG("SD:\t\t%d", SDC_CS); }

    BOOTLOG("------------------------------------------------");
    BOOTLOG("CONFIG:\tsizeof(store)=%u B | EEPROM_START=%u | EEPROM_END=%u | EEPROM_SIZE=%u", (unsigned)sizeof(config.store), (unsigned)EEPROM_START, (unsigned)(EEPROM_START + sizeof(config.store)),
            (unsigned)EEPROM_SIZE);
    BOOTLOG("------------------------------------------------");
    BOOTLOG("------------- EEPROM AFTER READ ----------------");
    BOOTLOG("fadeEnabled                      : %s", store.fadeEnabled ? "true" : "false");
    BOOTLOG("fadeStartDelay                   : %4s", fmtThousands(store.fadeStartDelay));
    BOOTLOG("fadeTarget                       : %4s", fmtThousands(store.fadeTarget));
    BOOTLOG("fadeStep                         : %4s", fmtThousands(store.fadeStep));
    BOOTLOG("------------------------------------------------");
    BOOTLOG("----------------- HEAP AND PSRAM ---------------");
    BOOTLOG("Total heap : %10s byte", fmtThousands(ESP.getHeapSize()));
    BOOTLOG("Free heap  : %10s byte", fmtThousands(ESP.getFreeHeap()));
    BOOTLOG(psramFound() ? "✅ PSRAM found!" : "❌ PSRAM not found!");
    BOOTLOG("Total PSRAM: %10s byte", fmtThousands(ESP.getPsramSize()));
    BOOTLOG("Free PSRAM : %10s byte", fmtThousands(ESP.getFreePsram()));
    BOOTLOG("------------------------------------------------");
}
