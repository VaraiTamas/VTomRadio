#ifndef config_h
#define config_h
#pragma once
#include "Arduino.h"
#include "common.h"
#include <SPI.h>
#include <LittleFS.h>
#include <EEPROM.h>
#include "../displays/widgets/widgetsconfig.h" //BitrateFormat

#define EEPROM_SIZE     1024 // 860-nál járok 2025.10.21 >> 1024 is bőven elég lesz majd
#define EEPROM_START    500
#define EEPROM_START_IR 0
#define EEPROM_START_2  10
#ifndef BUFLEN
#    define BUFLEN 170
#endif
#define PLAYLIST_PATH "/data/playlist.csv"
#define SSIDS_PATH    "/data/wifi.csv"
#define TMP_PATH      "/data/tmpfile.txt"
#define INDEX_PATH    "/data/index.dat"
#define THEME_PATH    "/data/theme.csv"
#define VOLCURVE_PATH "/data/volcurve.csv"

#define PLAYLIST_SD_PATH "/data/playlistsd.csv"
#define INDEX_SD_PATH    "/data/indexsd.dat"
#ifdef USE_DLNA                                          // DLNA mod
#    define PLAYLIST_DLNA_PATH "/data/playlist_dlna.csv" // DLNA mod
#    define INDEX_DLNA_PATH    "/data/indexdlna.dat"     // DLNA mod

#    define REAL_PLAYL (config.getMode() == PM_SDCARD ? PLAYLIST_SD_PATH : config.store.playlistSource == PL_SRC_DLNA ? PLAYLIST_DLNA_PATH : PLAYLIST_PATH)

#    define REAL_INDEX (config.getMode() == PM_SDCARD ? INDEX_SD_PATH : config.store.playlistSource == PL_SRC_DLNA ? INDEX_DLNA_PATH : INDEX_PATH)
#else
#    define REAL_PLAYL (config.getMode() == PM_WEB ? PLAYLIST_PATH : PLAYLIST_SD_PATH)
#    define REAL_INDEX (config.getMode() == PM_WEB ? INDEX_PATH : INDEX_SD_PATH)
#endif

#define MAX_PLAY_MODE     1
#define WEATHERKEY_LENGTH 58
#define MDNS_LENGTH       24

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
#    define ESP_ARDUINO_3 1
#endif

#define CONFIG_VERSION 12
#define BT_ALIAS_LENGTH 32

enum playMode_e : uint8_t { // DLNA mod
    PM_WEB = 0,
    PM_SDCARD = 1,
    PM_BLUETOOTH = 2,
};

#if IR_PIN != 255
extern QueueHandle_t irQueue;
#endif

enum PlaylistSource : uint8_t { PL_SRC_WEB = 0, PL_SRC_DLNA = 1 };

void u8fix(char* src);

void checkAllTasksStack();

struct theme_t {
    uint16_t background;
    uint16_t meta;
    uint16_t metabg;
    uint16_t metafill;
    uint16_t title1;
    uint16_t title2;
    uint16_t digit;
    uint16_t div;
    /*----- WEATHER -----*/
    uint16_t weather;
    /*----- VU WIDGET -----*/
    uint16_t vumax;
    uint16_t vumid;
    uint16_t vumin;
    uint16_t vupeak;
    uint16_t vulrbox;
    uint16_t vulrtext;
    /*----- CLOCK, DATE -----*/
    uint16_t clock;
    uint16_t clockbg;
    uint16_t seconds;
    uint16_t nameday;
    uint16_t nameday_label;
    uint16_t dow;
    uint16_t date;
    uint16_t buffer;
    /*----- IP -----*/
    uint16_t ip;
    uint16_t ip_bg;
    uint16_t ip_border;
    /*----- CHANNEL -----*/
    uint16_t ch;
    uint16_t ch_bg;
    uint16_t ch_border;
    /*----- BITRATE -----*/
    uint16_t bitrate;
    /*----- PLAYLIST -----*/
    uint16_t plcurrent;
    uint16_t plheader;
    uint16_t plcurrentfill;
    uint16_t plfooter;
    uint16_t headerline;
    uint16_t playlist[3];
    /*----- PRESETS -----*/
    uint16_t prst_card;
    uint16_t prst_button;
    uint16_t prst_accent;
    uint16_t prst_fav;
    uint16_t prst_fav_inactive;
    uint16_t prst_title1;
    uint16_t prst_title2;
    uint16_t prst_title3;
    uint16_t prst_line;
    /*----- BT CARDS -----*/
    uint16_t bt_background;
    uint16_t bt_card;
    uint16_t bt_border;
    uint16_t bt_focus;
    uint16_t bt_text;
    uint16_t bt_muted;
    uint16_t bt_connected;
    uint16_t bt_icon;
    uint16_t bt_button;
    uint16_t bt_codec_bg;
    uint16_t bt_codec_text;
    /*---- VOLUME WIDGET -----*/
    uint16_t vol_bg;
    uint16_t vol_border;
    uint16_t vol_inactive;
    uint16_t vol_low;
    uint16_t vol_mid;
    uint16_t vol_high;
    uint16_t vol_icon;
    /*---- WIFI WIDGET -----*/
    uint16_t wifi_bg;
    uint16_t wifi_border;
    uint16_t wifi_inactive;
    uint16_t wifi_low;
    uint16_t wifi_low_mid;
    uint16_t wifi_mid;
    uint16_t wifi_high;
    /*---- BT WIDGET -----*/
    uint16_t bt_widget_bg;
    uint16_t bt_widget_inactive;
    uint16_t bt_widget_active;
};
struct config_t {
    uint16_t config_set; // must be 0
    uint16_t version;
    uint8_t  volume;
    int8_t   balance;
    int8_t   trebble;
    int8_t   middle;
    int8_t   bass;
    uint16_t lastStation;
    uint16_t lastDlnaStation; // DLNA mod
    uint16_t countStation;
    uint8_t  lastSSID;
    bool     audioinfo;
    uint8_t  smartstart;
    int8_t   tzHour; // legacy fixed offset: kept for the EEPROM layout and the migration to tzRule
    int8_t   tzMin;  // legacy, see tzHour
    bool     vumeter;
    bool     vuBidirectional;
    uint8_t  softapdelay;
    bool     flipscreen;
    bool     invertdisplay;
    bool     numplaylist;
    bool     fliptouch;
    bool     dbgtouch;
    bool     dspon;
    uint8_t  brightness;
    uint8_t  contrast;
    char     sntp1[35];
    char     sntp2[35];
    bool     showweather;
    char     weatherlat[10];
    char     weatherlon[10];
    char     weatherkey[WEATHERKEY_LENGTH]; // unused since the switch to Open-Meteo; kept to preserve the EEPROM layout
    bool     vuPeak;
    uint16_t lastSdStation;
    bool     sdsnuffle;
    uint8_t  play_mode; // 0 WEB, 1 SD
    uint8_t  irtlp;
    bool     screensaverEnabled;
    uint16_t screensaverTimeout;
    bool     screensaverBlank;
    bool     screensaverPlayingEnabled;
    uint16_t screensaverPlayingTimeout;
    bool     screensaverPlayingBlank;
    char     mdnsname[24];
    bool     skipPlaylistUpDown;
    bool     encodersIndependent;
    uint16_t abuff;
    bool     watchdog;
    bool     nameday;
    bool     clockTtsEnabled;
    char     clockTtsLanguage[3];
    uint16_t clockTtsIntervalMinutes;
    bool     clockTtsOnlyWhenNoStream;
    bool     clockTtsQuietHoursEnabled;
    uint16_t clockTtsQuietFromMinutes;
    uint16_t clockTtsQuietToMinutes;
    uint16_t timeSyncInterval;
    uint16_t timeSyncIntervalRTC;
    uint16_t weatherSyncInterval;
    uint8_t  fadeEnabled;
    uint16_t fadeStartDelay;
    uint8_t  fadeTarget;
    uint8_t  fadeStep;
    // DLNA mod
    uint8_t playlistSource;
    uint8_t lastPlayedSource;
    uint8_t dateFormat;
    bool    playlistMovingCursor;
    bool    directChannelChange;
    uint8_t stationsListReturnTime;
    bool    stallWatchdog;
    bool    xTouchMirroring;
    bool    yTouchMirroring;
    uint8_t clockFontStyle;
    bool    clockFontMono;
    bool    clockAmPmStyle;
    int8_t  volumeCurveDb[21]; // step 1..21, dB values in range -60..0
    int8_t  wifiMinRssi;
    uint8_t btSourceLocalDac;
    char btAlias[BT_ALIAS_LENGTH];
    bool    btAutoConnect;
    bool    showSsid;
    int8_t  btSourceTrimDb;
    char    tzRule[48]; // POSIX TZ rule, includes the daylight saving switch
};
static_assert(EEPROM_START + sizeof(config_t) <= EEPROM_SIZE, "Configuration exceeds EEPROM capacity");
#if IR_PIN != 255
struct IRCommand {
    int  irBtnId;
    int  irBankId;
    bool hasBtnId;
    bool hasBank;
};

struct ircodes_t {
    uint64_t irVals[IR_BUTTON_COUNT][3];
};
#endif

struct station_t {
    char     name[BUFLEN];
    char     url[BUFLEN];
    char     title[BUFLEN];
    uint16_t bitrate;
    int      ovol;
};

struct neworkItem {
    char ssid[30];
    char password[40];
};

class Config {
  public:
    /* ----- Auto On-Off Timer --original in private class--- */
    template <class T> int eepromWrite(int ee, const T& value) {
        const uint8_t* p = (const uint8_t*)(const void*)&value;
        int            i;
        for (i = 0; i < sizeof(value); i++) { EEPROM.write(ee++, *p++); }
        EEPROM.commit();
        return i;
    }

    template <class T> int eepromRead(int ee, T& value) {
        uint8_t* p = (uint8_t*)(void*)&value;
        int      i;
        for (i = 0; i < sizeof(value); i++) { *p++ = EEPROM.read(ee++); }
        return i;
    }
    /* ----- Auto On-Off Timer --original in private class--- */
    config_t  store;
    station_t station;
    theme_t   theme;
#if IR_PIN != 255
    int       irBtnId;
    uint8_t   irBankId;
    ircodes_t ircodes;
#endif
    BitrateFormat configFmt = BF_UNKNOWN;
    neworkItem    ssids[5];
    uint8_t       ssidsCount;
    uint16_t      sleepfor;
    uint32_t      sdResumePos;
    uint16_t      stopedSdStationId = -1; // "módosítás" új változó a player.stop ad neki értéket.
    bool          isClockTTS;             // "módosítás" Ha aktív a clockTTS
    bool          emptyFS;
    uint16_t      vuRefLevel;
    uint16_t      screensaverTicks;
    uint16_t      screensaverPlayingTicks;
    bool          isScreensaver;
    int           newConfigMode;
    char          tmpBuf[BUFLEN];
    char          tmpBuf2[BUFLEN];
    char          ipBuf[16];
    char          _stationBuf[BUFLEN / 2];
    bool          pendingSmartStart; // Zászló a Smart Start indítási szándék jelzésére

  public:
    Config() {};
    // void save();
#if IR_PIN != 255
    void loadIR();
    bool saveIR(const ircodes_t& codes);
#endif
    void    init();
    bool    setBtSourceTrimDb(int8_t db);
    void    loadTheme();
    bool    loadThemeFromFile(const char* path = THEME_PATH);
    bool    saveThemeToFile();
    bool    applyThemeCsv(const char* csvData);
    bool    loadVolumeCurveFromFile(const char* path = VOLCURVE_PATH);
    bool    saveVolumeCurveToFile(const char* path = VOLCURVE_PATH);
    bool    applyVolumeCurveCsv(const char* csvData, String* errorOut = nullptr);
    String  volumeCurveToCsv() const;
    void    setDefaultVolumeCurve();
    bool    setThemeColorByName(const char* name, uint8_t r, uint8_t g, uint8_t b);
    bool    getThemeColorByName(const char* name, uint16_t& color) const;
    String  themeToJson() const;
    uint8_t setVolume(uint8_t val);
    void    saveVolume();
    void    setTone(int8_t bass, int8_t middle, int8_t trebble);
    void    setBalance(int8_t balance);
    uint8_t setLastStation(uint16_t val);
    uint8_t setCountStation(uint16_t val);
    uint8_t setLastSSID(uint8_t val);
    void    setTitle(const char* title);
    void    setStation(const char* station);
    void    escapeQuotes(const char* input, char* output, size_t maxLen);
    bool    parseCSV(const char* line, char* name, size_t nameSize, char* url, size_t urlSize, int& ovol);
    bool    parseJSON(const char* line, char* name, size_t nameSize, char* url, size_t urlSize, int& ovol);
    bool    parseWsCommand(const char* line, char* cmd, char* val, uint8_t cSize);
    bool    parseSsid(const char* line, char* ssid, char* pass);
    bool    loadStation(uint16_t station);
    bool    initNetwork();
    bool    saveWifi();
    void    setTimeConf();
    void    ensureTimeConf();
    bool    saveWifiCredentials(const char* post);
    bool    isSmartStartEnabled() const { return store.smartstart == 1; }
    void    setSmartStartEnabled(bool enabled);
    void    setVuBidirectional(bool val);
    void    setBitrateFormat(BitrateFormat fmt) { configFmt = fmt; }
    void    initPlaylist();
    void    indexPlaylist();
#ifdef USE_DLNA // DLNA mod
    void indexDLNAPlaylist();
    void initDLNAPlaylist();
    bool resumeAfterModeChange;
    bool isBooting;
#endif
    void     initSDPlaylist();
    void     changeMode(int newmode = -1, bool bluetoothTransition = false);
    bool     selectInput(inputSource_e source);
    uint16_t playlistLength();
    uint16_t lastStation() {
#ifdef USE_SD
        if (getMode() == PM_SDCARD) { return store.lastSdStation; }
#endif
#ifdef USE_DLNA
        if (store.playlistSource == PL_SRC_DLNA) { return store.lastDlnaStation; }
#endif
        return store.lastStation;
    }
    void lastStation(uint16_t newstation) {
#ifdef USE_SD
        if (getMode() == PM_SDCARD) {
            saveValue(&store.lastSdStation, newstation);
            return;
        }
#endif
#ifdef USE_DLNA
        if (store.playlistSource == PL_SRC_DLNA) {
            saveValue(&store.lastDlnaStation, newstation);
            return;
        }
#endif
        saveValue(&store.lastStation, newstation);
    }
    char*    stationByNum(uint16_t num);
    bool     setTimezoneRule(const char* rule);
    void     setBrightness(bool dosave = false);
    void     setDspOn(bool dspon, bool saveval = true);
    void     sleepForAfter(uint16_t sleepfor, uint16_t sleepafter = 0);
    void     bootInfo();
    void     doSleepW();
    void     setSnuffle(bool sn);
    uint8_t  getMode() { return store.play_mode /* & 0b11*/; }
    bool     isDlnaMode() {
#ifdef USE_DLNA
        return getMode() == PM_WEB && store.playlistSource == PL_SRC_DLNA;
#else
        return false;
#endif
    }
    void     initPlaylistMode();
    void     reset();
    void     enableScreensaver(bool val);
    void     setScreensaverTimeout(uint16_t val);
    void     setScreensaverBlank(bool val);
    void     setScreensaverPlayingEnabled(bool val);
    void     setScreensaverPlayingTimeout(uint16_t val);
    void     setScreensaverPlayingBlank(bool val);
    void     setSntpOne(const char* val);
    void     setShowweather(bool val);
    bool     setWeatherLat(const char* val);
    bool     setWeatherLon(const char* val);
    void     refreshWeather();
    void     setSDpos(uint32_t val);
#if IR_PIN != 255
    void setIrBtn(int val);
#endif
    void  resetSystem(const char* val, uint8_t clientId);
    bool  littlefsCleanup();
    void  waitConnection();
    char* ipToStr(IPAddress ip);
    bool  prepareForPlaying(uint16_t stationId);
    void  configPostPlaying(uint16_t stationId);
    FS*   SDPLFS() { return _SDplaylistFS; }
    bool  isRTCFound() { return _rtcFound; };

    template <typename T> size_t getAddr(const T* field) const { return (size_t)((const uint8_t*)field - (const uint8_t*)&store) + EEPROM_START; }

    template <typename T> void saveValue(T* field, const T& value, bool commit = true, bool force = false) {
        if (*field == value && !force) { return; }
        *field = value;
        size_t address = getAddr(field);
        EEPROM.put(address, value);
        if (commit) { EEPROM.commit(); }
    }

    void saveValue(char* field, const char* value, size_t N, bool commit = true, bool force = false) {
        if (strcmp(field, value) == 0 && !force) { return; }
        strlcpy(field, value, N);
        size_t address = getAddr(field);
        size_t fieldlen = strlen(field);
        for (size_t i = 0; i <= fieldlen; i++) { EEPROM.write(address + i, field[i]); }
        if (commit) { EEPROM.commit(); }
    }

    uint32_t getChipId() {
        uint32_t chipId = 0;
        for (int i = 0; i < 17; i = i + 8) { chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i; }
        return chipId;
    }

  private:
    // template <class T> int eepromWrite(int ee, const T& value);  /* ----- Auto On-Off Timer --original in private class--- */
    // template <class T> int eepromRead(int ee, T& value);  /* ----- Auto On-Off Timer --original in private class--- */
    bool        _bootDone;
    bool        _rtcFound;
    FS*         _SDplaylistFS;
    void        setDefaults();
    static void doSleep();
    uint16_t    color565(uint8_t r, uint8_t g, uint8_t b);
    void        _initHW();
    bool        _isFSempty();
    void        _setDefaultTheme();
    bool        _saveWeatherCoordinate(char* field, const char* val, uint8_t limit);
    uint16_t    _randomStation() {
        randomSeed(esp_random() ^ millis());
        uint16_t station = random(1, store.countStation);
        return station;
    }
};

extern Config config;

#define REF_BY_LAYOUT(store, field, ly) ((ly) == 1 ? (store).field##Str : (ly) == 2 ? (store).field##Bbx : (ly) == 3 ? (store).field##Std : (store).field##Def)

#endif
