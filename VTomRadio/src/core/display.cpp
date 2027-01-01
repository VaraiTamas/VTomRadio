#include "Arduino.h"
#include "options.h"
#include "WiFi.h"
#include "time.h"
#include "config.h"
#include "display.h"
#include "presets.h"
#include "inputselect.h"
#include "player.h"
#include "network.h"
#include "netserver.h"
#include "timekeeper.h"
#include "../pluginsManager/pluginsManager.h"
#include "../displays/display_select.h"
#include "../displays/widgets/widgets.h"
#include "../displays/widgets/pages.h"
#include "../displays/tools/language.h"
#include "fonts.h"
#include "touchscreen.h"
#ifdef USE_BLUETOOTH
#include "bluetooth.h"
#include "bt_display_info.h"
#endif
#include "../ui_lvgl/ui_runtime.h"
#include "../ui_lvgl/stations_screen.h"
#include "../ui_lvgl/inputselect_screen.h"
#include "../ui_lvgl/menu_screen.h"
#include "../ui_lvgl/btdevices_screen.h"
// #define LGFX_USE_PNG

Display display;

#ifndef CORE_STACK_SIZE
#    define CORE_STACK_SIZE 1024 * 8 // 4
#endif
#ifndef DSP_TASK_CORE_ID
#    define DSP_TASK_CORE_ID (configNUMBER_OF_CORES > 1 && ARDUINO_RUNNING_CORE == 1 ? 1 : 0)
#endif
#ifndef DSP_TASK_PRIORITY
// Share CPU time with Arduino's priority-1 loopTask, which fills the stream buffer.
#    define DSP_TASK_PRIORITY (DSP_TASK_CORE_ID == ARDUINO_RUNNING_CORE ? 1 : 3)
#endif
#ifndef DSP_TASK_DELAY
#    define DSP_TASK_DELAY pdMS_TO_TICKS(30) // cap for 50 fps
#endif

#ifndef DISPLAY_QUEUE_LENGTH
#    define DISPLAY_QUEUE_LENGTH 20
#endif

#ifndef DSP_LVGL_TASK_DELAY
#    define DSP_LVGL_TASK_DELAY pdMS_TO_TICKS(10) // shorter cycle while an LVGL screen is active, so scrolling and input stay responsive
#endif

#ifndef DSP_VU_TASK_DELAY
#    define DSP_VU_TASK_DELAY pdMS_TO_TICKS(8) // shorter cycle while the VU meter is drawn, so it follows the music
#endif

#define DSP_QUEUE_TICKS 0

#ifndef DSQ_SEND_DELAY
#    define DSQ_SEND_DELAY pdMS_TO_TICKS(200)
#endif

QueueHandle_t displayQueue;

static void purgeQueuedRequestType(displayRequestType_e type) {
    if (displayQueue == NULL) { return; }
    requestParams_t keep[DISPLAY_QUEUE_LENGTH];
    size_t          keepCount = 0;
    requestParams_t item;
    while (xQueueReceive(displayQueue, &item, 0) == pdTRUE) {
        if (item.type != type && keepCount < (sizeof(keep) / sizeof(keep[0]))) { keep[keepCount++] = item; }
    }
    for (size_t i = 0; i < keepCount; i++) { xQueueSend(displayQueue, &keep[i], 0); }
}

void Display::purgeQueuedRequestType(displayRequestType_e type) {
    ::purgeQueuedRequestType(type);
}

static void loopDspTask(void* pvParameters) {
    while (true) {
#ifndef DUMMYDISPLAY
        if (displayQueue == NULL) { break; }
        if (timekeeper.loop0()) {
#    if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
            if (network.status == CONNECTED || network.status == SDREADY) {
#        if LVGL_UI_AVAILABLE
                if (!lvgl_ui::active()) touchscreen.loop();
#        else
                touchscreen.loop();
#        endif
            }
#    endif
#    ifdef NAMEDAYS_FILE
            display.loopNameday(false);
#    endif
            display.loop();
#    ifndef NETSERVER_LOOP1
            netserver.loop();
#    endif
        }
#else
        timekeeper.loop0();
#    ifndef NETSERVER_LOOP1
        netserver.loop();
#    endif
#endif
#if LVGL_UI_AVAILABLE && !defined(DUMMYDISPLAY)
        vTaskDelay(lvgl_ui::active() ? DSP_LVGL_TASK_DELAY : display.vuVisible() ? DSP_VU_TASK_DELAY : DSP_TASK_DELAY);
#elif !defined(DUMMYDISPLAY)
        vTaskDelay(display.vuVisible() ? DSP_VU_TASK_DELAY : DSP_TASK_DELAY);
#else
        vTaskDelay(DSP_TASK_DELAY);
#endif
    }
    vTaskDelete(NULL);
}

static TaskHandle_t dspTaskHandle = nullptr; // panel commands must come from this task

void Display::_createDspTask() {
    xTaskCreatePinnedToCore(loopDspTask, "DspTask", CORE_STACK_SIZE, NULL, DSP_TASK_PRIORITY, &dspTaskHandle, DSP_TASK_CORE_ID); //"task_prioritas"
}

#ifndef DUMMYDISPLAY
//============================================================================================================================
DspCore dsp;

Page* pages[] = {new Page(), new Page(), new Page(), new Page(), new Page(), new Page(), new Page(), new Page()};

#    if !((DSP_MODEL == DSP_ST7735 && DTYPE == INITR_BLACKTAB) || DSP_MODEL == DSP_ST7789 || DSP_MODEL == DSP_ST7796 || DSP_MODEL == DSP_ILI9488 || DSP_MODEL == DSP_ILI9486 || \
          DSP_MODEL == DSP_ILI9341 || DSP_MODEL == DSP_ILI9225 || DSP_MODEL == DSP_ST7789_170 || DSP_MODEL == DSP_SSD1322)
#        undef BITRATE_FULL
#        define BITRATE_FULL false
#    endif

void returnPlayer() {
    display.putRequest(NEWMODE, PLAYER);
}

Display::~Display() {
    delete _pager;
    delete _footer;
    delete _plwidget;
    delete _nums;
    delete _clock;
    delete _meta;
    delete _title1;
    delete _title2;
    delete _plcurrent;
}

void Display::init() {
    Serial.print("##[BOOT]#\tdisplay.init\t\n");
#    if LIGHT_SENSOR != 255
    analogSetAttenuation(ADC_0db);
#    endif
    _bootStep = 0;
    // --- HARDVER INIT ---
    dsp.initDisplay(); // void DspCore::initDisplay() - Ez a függvény hívja meg a display inicializálását, ami a DspCore osztályban van definiálva. Ez a függvény felelős a kijelző beállításáért és
                       // előkészítéséért a használatra.

    if (!loadFonts()) {
        Serial.println("[FONT] ERROR: One or more binding fonts are missing from LittleFS!");
    } else {
        Serial.println("[FONT] Binding fonts successfully loaded.");
    }

    // --- QUEUE ---
    displayQueue = xQueueCreate(DISPLAY_QUEUE_LENGTH, sizeof(requestParams_t)); // Increased from 5 to 20 for better handling of rapid channel switches
    while (displayQueue == NULL) { delay(1); }
    _pager = new Pager();
    _footer = new Page();
    _plwidget = new PlayListWidget();
    _nums = new NumWidget();
    _clock = new ClockWidget();
    _meta = new ScrollWidget();
    _title1 = new ScrollWidget();
    _plcurrent = new ScrollWidget();
    _createDspTask();
    while (_bootStep == 0) { delay(10); }
    Serial.println("done");
}

uint16_t Display::width() {
    return dsp.width();
}

uint16_t Display::height() {
    return dsp.height();
}

void Display::_bootScreen() {
    if (!_pager) return;
    _boot = new Page();
    _boot->addWidget(new ProgressWidget(bootWdtConf, bootPrgConf, 0xFFFF, 0));
    _bootstring = (textBoxWidget*)&_boot->addWidget(
        new textBoxWidget(bootstrConf, 50, true, 0xFFFF, 0, config.theme.ip_border)); 
    _pager->addPage(_boot);
    _pager->setPage(_boot, true);
    dsp.drawLogo(bootLogoTop);
    _bootStep = 1;
}

void Display::_buildPager() {
    _meta->init("*", metaConf, config.theme.meta, config.theme.metabg);
    _title1->init("*", title1Conf, config.theme.title1, config.theme.background);
    _clock->init(clockConf, 0, 0);
    _plcurrent->init("*", playlistConf, config.theme.plcurrent, config.theme.plheader); // scrollwidget
    _plwidget->init(_plcurrent);
    _plcurrent->moveTo({TFT_FRAMEWDT, (uint16_t)(_plwidget->currentTop()), (int16_t)playlistConf.width});

#    ifndef HIDE_TITLE2
    _title2 = new ScrollWidget("*", title2Conf, config.theme.title2, config.theme.background);
#    endif

    _plbackground = new FillWidget(playlBGConf, config.theme.plcurrentfill);

#    if DSP_INVERT_TITLE || defined(DSP_OLED)
    _metabackground = new FillWidget(metaBGConf, config.theme.metafill);
#    else
    _metabackground = new FillWidget(metaBGConfInv, config.theme.metafill);
#    endif

#    ifndef HIDE_VU
#        ifdef VU_HAS_DUAL_CONF
    _vuwidget = new VuWidget(vuConf, vuConfBidirectional, config.theme.vumax, config.theme.vumid, config.theme.vumin, config.theme.background);
#        else
    _vuwidget = new VuWidget(vuConf, config.theme.vumax, config.theme.vumid, config.theme.vumin, config.theme.background);
#        endif
#    endif

#    ifndef HIDE_HEAPBAR
    _heapbar = new SliderWidget(heapbarConf, config.theme.buffer, config.theme.background, psramInit() ? 300000 : 1600 * config.store.abuff);
#    endif

#    ifndef HIDE_VOL
    _volwidget = new VolumeWidget(&dsp, volConf);
#    endif

#    ifndef HIDE_IP
    _ipbox = new textBoxWidget(ipBoxConf, 30, false, config.theme.ip, config.theme.ip_bg, config.theme.ip_border);
#    endif

#    ifndef HIDE_RSSI
#        ifdef USE_BLUETOOTH
    _btwidget = new BtWidget(&dsp, &btConf);
    _btwidget->setConnected(bluetooth.connected());
#        endif
    _wifiwidget = new WifiWidget(&dsp, &wifiConf);
#    endif

    _nums->init(numConf, 10, false, config.theme.digit, config.theme.background);

#    ifndef HIDE_WEATHER
    _weather = new ScrollWidget("\007", weatherConf, config.theme.weather, config.theme.background);
#    endif

    _chbox = new textBoxWidget(chBoxConf, 12, false, config.theme.ch, config.theme.ch_bg, config.theme.ch_border);
    if (_chbox) { _footer->addWidget(_chbox); }
    if (_volwidget) { _footer->addWidget(_volwidget); }
    if (_ipbox) { _footer->addWidget(_ipbox); }
    if (_btwidget) { _footer->addWidget(_btwidget); }
    if (_wifiwidget) { _footer->addWidget(_wifiwidget); }
    if (_heapbar) { _footer->addWidget(_heapbar); }
    if (_metabackground) { pages[PG_PLAYER]->addWidget(_metabackground); }
    pages[PG_PLAYER]->addWidget(_meta);
    pages[PG_PLAYER]->addWidget(_title1);
    if (_title2) { pages[PG_PLAYER]->addWidget(_title2); }
    if (_weather) { pages[PG_PLAYER]->addWidget(_weather); }

    _bitratewidget = new BitrateWidget(bitrateConf, config.theme.bitrate, config.theme.background);
    _bitratewidget->setActive(true);
    pages[PG_PLAYER]->addWidget(_bitratewidget);

#    ifdef NAMEDAYS_FILE
    _namedaywidget = new NamedayWidget();
    _namedaywidget->init(namedayConf, config.theme.nameday, config.theme.background);
    _namedaywidget->setActive(true);
    pages[PG_PLAYER]->addWidget(_namedaywidget);
#    endif

    if (_vuwidget) { pages[PG_PLAYER]->addWidget(_vuwidget); }
#    ifdef BUFWARN_SIZE
    _bufwarn = new BufWarnWidget(&dsp, BUFWARN_LEFT, BUFWARN_TOP, BUFWARN_SIZE);  // (MB) low buffer "!" next to the VU meter
    if (_bufwarn) { pages[PG_PLAYER]->addWidget(_bufwarn); }
#    endif
    pages[PG_PLAYER]->addWidget(_clock);
    pages[PG_SCREENSAVER]->addWidget(_clock);
    pages[PG_PLAYER]->addPage(_footer);
    if (_metabackground) { pages[PG_DIALOG]->addWidget(_metabackground); }
    pages[PG_DIALOG]->addWidget(_meta);
    pages[PG_DIALOG]->addWidget(_nums);
    pages[PG_DIALOG]->addPage(_footer);
    pages[PG_PLAYLIST]->addWidget(_plcurrent); // scrollwidget
    pages[PG_PLAYLIST]->addWidget(_plwidget);
    for (const auto& p : pages) { _pager->addPage(p); }
}

void Display::_apScreen() {
    if (_boot) { _pager->removePage(_boot); }
    _boot = new Page();
#    if DSP_INVERT_TITLE || defined(DSP_OLED)
    _boot->addWidget(new FillWidget(metaBGConf, config.theme.metafill));
#    else
    _boot->addWidget(new FillWidget(metaBGConfInv, config.theme.metafill));
#    endif
    ScrollWidget* bootTitle = (ScrollWidget*)&_boot->addWidget(new ScrollWidget("*", apTitleConf, config.theme.meta, config.theme.metabg));
    bootTitle->setText("VTom Radio AP Mode");
    TextWidget* apname = (TextWidget*)&_boot->addWidget(new TextWidget(apNameConf, 30, false, config.theme.title1, config.theme.background));
    apname->setText(LANG::apNameTxt);
    TextWidget* apname2 = (TextWidget*)&_boot->addWidget(new TextWidget(apName2Conf, 30, false, config.theme.clock, config.theme.background));
    apname2->setText(apSsid);
    TextWidget* appass = (TextWidget*)&_boot->addWidget(new TextWidget(apPassConf, 30, false, config.theme.title1, config.theme.background));
    appass->setText(LANG::apPassTxt);
    TextWidget* appass2 = (TextWidget*)&_boot->addWidget(new TextWidget(apPass2Conf, 30, false, config.theme.clock, config.theme.background));
    appass2->setText(apPassword);
    ScrollWidget* bootSett = (ScrollWidget*)&_boot->addWidget(new ScrollWidget("*", apSettConf, config.theme.title2, config.theme.background));
    bootSett->setText(config.ipToStr(WiFi.softAPIP()), LANG::apSettFmt);
    _pager->addPage(_boot);
    _pager->setPage(_boot);
}

void Display::_start() {
    if (_boot) { _pager->removePage(_boot); }
    if (network.status != CONNECTED && network.status != SDREADY) {
        _apScreen();
        _bootStep = 2;
        return;
    }
    _buildPager();
    _playerWidgetsReady = true;
    _mode = PLAYER;
#ifdef USE_BLUETOOTH
    if (config.getMode() != PM_BLUETOOTH)
#endif
    config.setTitle(LANG::const_PlReady);

    _pager->setPage(pages[PG_PLAYER]);

    if (_heapbar) {
        _heapbar->lock(!config.store.audioinfo);
        if (config.store.audioinfo) { _heapbar->setValue(player.inBufferFilled()); }
    }

    if (_weather) { _weather->lock(!config.store.showweather); }
    if (_weather && config.store.showweather) { _weather->setText(LANG::const_getWeather); } // Üres string.

    if (_vuwidget) { _vuwidget->lock(); }
#ifdef USE_BLUETOOTH
    if (config.getMode() == PM_BLUETOOTH) _layoutChange(false);
#endif

    if (_wifiwidget) { _wifiwidget->setRSSI(WiFi.RSSI()); }
#    ifndef HIDE_IP
    if (_ipbox) { _ipbox->setText(config.ipToStr(WiFi.localIP()), iptxtFmt); }
#    endif
    _volume();
    _station();
#ifdef USE_BLUETOOTH
    if (config.getMode() == PM_BLUETOOTH) {
        _title();
        putRequest(DBITRATE);
    }
#endif
    _time(false);
    _bootStep = 2;
    pm.on_display_player();
} // _start vége

void Display::_showDialog(const char* title) {
    dsp.setScrollId(NULL);
    _pager->setPage(pages[PG_DIALOG]);
#    ifdef META_MOVE
    _meta->moveTo(metaMove);
#    endif
    _meta->setAlign(WA_CENTER);
    _meta->setText(title);
} // _showDialog vége

void Display::_refreshThemeColors() {
    if (_meta) { _meta->setColors(config.theme.meta, config.theme.metabg); }
    if (_title1) { _title1->setColors(config.theme.title1, config.theme.background); }
    if (_title2) { _title2->setColors(config.theme.title2, config.theme.background); }
    if (_metabackground) { _metabackground->setColors(config.theme.metafill, config.theme.metafill); }
    if (_weather) { _weather->setColors(config.theme.weather, config.theme.background); }
    if (_nums) { _nums->setColors(config.theme.digit, config.theme.background); }
    if (_plcurrent) { _plcurrent->setColors(config.theme.plcurrent, config.theme.plheader); }
    if (_plbackground) { _plbackground->setColors(config.theme.plcurrentfill, config.theme.plcurrentfill); }
    if (_ipbox) { _ipbox->setColors(config.theme.ip, config.theme.ip_bg, config.theme.ip_border); }
    if (_chbox) { _chbox->setColors(config.theme.ch, config.theme.ch_bg, config.theme.ch_border); }
    if (_heapbar) { _heapbar->setColors(config.theme.buffer, config.theme.background); }
    if (_btwidget) { _btwidget->invalidate(); }
}

void Display::_swichMode(displayMode_e newmode) {
    if (newmode == _mode || (network.status != CONNECTED && network.status != SDREADY)) { return; }
    const displayMode_e prevMode = _mode;
#    if LVGL_UI_AVAILABLE
    if (lvgl_ui::active()) {
        lvgl_ui::hide();
#        if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
        touchscreen.cancelGesture();
#        endif
    }
#    endif
    _mode = newmode;
    dsp.setScrollId(NULL);
    if (newmode == PLAYER) {
        if (prevMode == NUMBERS) {
            purgeQueuedRequestType(NEXTSTATION);
            purgeQueuedRequestType(NEWTITLE); // Clear stale title updates to avoid delayed metadata display
        }
        _clock->moveBack();
        _refreshThemeColors();
        numOfNextStation = 0;
        _meta->setAlign(metaConf.widget.align);
        _station();
        if (prevMode == INPUTSELECT || prevMode == MENU || prevMode == BTDEVICES) { _title(); }
        config.isScreensaver = false;
        _pager->setPage(pages[PG_PLAYER]);
        if (_nums) { _nums->setText(""); }
        if (_vuwidget) { _vuwidget->lock(!config.store.vumeter); }
        putRequest(DBITRATE);
        config.setDspOn(config.store.dspon, false);
        pm.on_display_player();
    }

    if (newmode == SCREENSAVER || newmode == SCREENBLANK) {
        config.isScreensaver = true;
        _pager->setPage(pages[PG_SCREENSAVER]);
        if (newmode == SCREENBLANK) {
            _clock->clear();
            config.setDspOn(false, false);
        }
    } else {
        config.screensaverTicks = SCREENSAVERSTARTUPDELAY;
        config.screensaverPlayingTicks = SCREENSAVERSTARTUPDELAY;
        config.isScreensaver = false;
#    if PWR_AMP != 255 // "PWR_AMP"
        digitalWrite(PWR_AMP, HIGH);
#    endif
    }

    if (newmode == VOL) {
#    ifndef HIDE_IP
        _showDialog(LANG::const_DlgVolume);
#    else
        _showDialog(config.ipToStr(WiFi.localIP()));
#    endif
        _nums->setText(config.store.volume, numtxtFmt);
    }
    if (newmode == NUMBERS) { _showDialog(""); }
#    ifdef UPD_SCREEN
    if (newmode == UPDATING) { _updScreen(); } // (MB) update screen with a progress bar
#    else
    if (newmode == UPDATING) { _showDialog(LANG::const_DlgUpdate); }
#    endif
    if (newmode == SLEEPING) {
        _showDialog("SLEEPING");
        delay(2000);
        dsp.clearDsp();
        config.doSleepW();
    }
    if (newmode == SDCHANGE) { _showDialog(LANG::const_waitForSD); }
    if (newmode == NUMBERS) { _showDialog(""); }
#    if (DSP_MODEL == DSP_ILI9488) || (DSP_MODEL == DSP_ST7796)
    if (newmode == PRESETS) {
        // Drop stale player-mode draw requests so they cannot paint over the presets screen.
        resetQueue();
        _pager->setPage(pages[PG_PRESETS], true);
        presets_drawScreen();
    }
#    endif
    if (newmode == MENU) {
#    if LVGL_UI_AVAILABLE
        resetQueue();
        // The menu repaints the whole panel; a black clear first would push the slow 24-bit SPI frame twice.
        _pager->setPage(pages[PG_MENU], true, false);
        if (!menu_ui::show()) {
            Serial.println("[LVGL] Unable to open menu; returning to player");
            _swichMode(PLAYER);
            return;
        }
#        if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
        touchscreen.cancelGesture();
#        endif
#    else
        _swichMode(PLAYER);
        return;
#    endif
    }
    if (newmode == BTDEVICES) {
#    if LVGL_BT_UI_AVAILABLE
        resetQueue();
        _pager->setPage(pages[PG_BTDEVICES], true);
        if (!btdevices_ui::show()) {
            Serial.println("[LVGL] Unable to open Bluetooth devices; returning to menu");
            _swichMode(MENU);
            return;
        }
#        if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
        touchscreen.cancelGesture();
#        endif
#    else
        _swichMode(PLAYER);
        return;
#    endif
    }
    if (newmode == INPUTSELECT) {
        inputSelectIndex = config.getMode() == PM_BLUETOOTH ? INPUT_BLUETOOTH :
                           config.getMode() == PM_SDCARD ? INPUT_SD : config.isDlnaMode() ? INPUT_DLNA : INPUT_WEB;
        inputSelectIndex = inputSelect_normalizeSelection(inputSelectIndex);
        resetQueue();
        _pager->setPage(pages[PG_INPUTSELECT], true);
#    if LVGL_UI_AVAILABLE
        if (!inputselect_ui::show(inputSelectIndex)) {
            Serial.println("[LVGL] Unable to open input selector; returning to player");
            _swichMode(PLAYER);
            return;
        }
#        if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
        touchscreen.cancelGesture();
#        endif
#    else
        inputSelect_drawScreen(inputSelectIndex);
#    endif
        timekeeper.waitAndReturnPlayer(config.store.stationsListReturnTime);
    }
    if (newmode == STATIONS) {
        _refreshThemeColors();
        // Drop stale player-mode draw requests so they cannot paint one extra old frame.
        resetQueue();
        // Prevent ScrollWidget pre-draw during page activation to avoid an empty-row flash.
        _plcurrent->lock(true);
        // Ensure no stale current-row text is visible before the fresh playlist draw.
        _plcurrent->setText("");
        _pager->setPage(pages[PG_PLAYLIST], true);
        currentPlItem = config.lastStation();
        _plcurrent->unlock();
#    if LVGL_UI_AVAILABLE
        _plcurrent->setActive(false, false);
        if (stations_ui::show(currentPlItem)) {
#        if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
            touchscreen.cancelGesture();
#        endif
            timekeeper.waitAndReturnPlayer(config.store.stationsListReturnTime);
            return;
        }
#        if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
        touchscreen.cancelGesture();
#        endif
        Serial.println("[LVGL] Unable to open station list; returning to player");
        _swichMode(PLAYER);
#    else
        _plwidget->init(_plcurrent);
        _drawPlaylist();
#    endif
    }
} // _swichMode vége

void Display::resetQueue() {
    if (displayQueue != NULL) { xQueueReset(displayQueue); }
}

bool Display::vuVisible() {
    return _mode == PLAYER && _vuwidget && !_vuwidget->locked();
}

void Display::_drawPlaylist() {
#    if LVGL_UI_AVAILABLE
    if (_mode == STATIONS && lvgl_ui::active()) {
        stations_ui::update(currentPlItem);
        timekeeper.waitAndReturnPlayer(config.store.stationsListReturnTime);
    }
#    else
    _plwidget->drawPlaylist(currentPlItem);
    timekeeper.waitAndReturnPlayer(config.store.stationsListReturnTime);
#    endif
}

void Display::_drawNextStationNum(uint16_t num) {
    timekeeper.waitAndReturnPlayer(config.store.stationsListReturnTime); // Visszatérési idő a főképernyőre.
    _meta->setText(config.stationByNum(num));
    _nums->setText(num, "%d");
}

void Display::putRequest(displayRequestType_e type, int payload) {
    if (displayQueue == NULL) { return; }
    if (type == UPDPROGRESS) { // (MB) bypasses the queue: only the latest value matters, and a full queue must not stall the upload
        _updPctShared = payload;
        return;
    }
    switch (type) {
        case DRAWPLAYLIST:
        case NEWTITLE:
        case NEWSTATION:
        case DBITRATE:
        case PSTART:
        case PSTOP:
        case AUDIOINFO:
        case DSPRSSI:
        case DRAWVOL:
        case DRAWINPUTSELECT:
            purgeQueuedRequestType(type);
            break;
        default:
            break;
    }
    requestParams_t request;
    request.type = type;
    request.payload = payload;
    xQueueSend(displayQueue, &request, DSQ_SEND_DELAY);
}

void Display::_layoutChange(bool played) { // Player START vagy STOP után hívódik meg, hogy a VU meter helyét és láthatóságát a config alapján beállítsa.
#ifdef USE_BLUETOOTH
    if (config.getMode() == PM_BLUETOOTH) {
        const bool locked = !config.store.vumeter;
        if (_vuwidget && _vuwidget->locked() != locked) _vuwidget->lock(locked);
        return;
    }
#endif
    if (config.store.vumeter && _vuwidget) {
        if (played) {
            if (_vuwidget) { _vuwidget->unlock(); }

        } else {
            if (_vuwidget) {
                if (!_vuwidget->locked()) { _vuwidget->lock(); }
            }
        }
    } else {
        if (played) {}
    }
}

void Display::applyVuModeChange() {
    if (!_vuwidget) { return; }
    _vuwidget->switchMode(config.store.vuBidirectional);
    _layoutChange(player.isRunning());
}

void Display::invalidateThemeWidgets() {
    if (_locked) { return; }
    if (_wifiwidget) { _wifiwidget->invalidate(); }
    if (_btwidget) { _btwidget->invalidate(); }
}

void Display::_redrawScreen() {
#    if LVGL_UI_AVAILABLE
    if (lvgl_ui::active()) {
        lvgl_ui::refresh();
        return;
    }
#    endif
    _pager->redraw();
}

void Display::loop() {
    static uint32_t lastNetworkInfoSwitchMs = 0;
    static bool networkInfoSwitchStarted = false;
    static bool showSsid = false;

    if (_bootStep == 0) {
        _pager->begin();
        _bootScreen();
        return;
    }
#    if LVGL_UI_AVAILABLE
    if (lvgl_ui::active()) lvgl_ui::loop();
#        if LVGL_BT_UI_AVAILABLE
    if (_mode == BTDEVICES) btdevices_ui::tick();
#        endif
#    else
    if (_mode == STATIONS) _plcurrent->loop(); // Ez hajtja az X irányú görgetést a lejátszási listában, ahol a hosszabb szövegek vannak.
#    endif
    if (displayQueue == NULL || _locked) { return; }
#    ifdef USE_BLUETOOTH
    if (_btwidget) { _btwidget->setConnected(bluetooth.connected()); }
#    endif
    _pager->loop();
#    ifdef UPD_SCREEN
    if (_mode == UPDATING && _updPage) {
        const int pct = _updPctShared;
        if (pct >= 0 && pct != _updPctDrawn) {
            _updPctDrawn = pct;
            _updProgress(pct);
        }
    }
#    endif
    requestParams_t request;
    if (xQueueReceive(displayQueue, &request, DSP_QUEUE_TICKS)) {
        bool pm_result = true;
        pm.on_display_queue(request, pm_result);
        if (pm_result) {
            switch (request.type) {
                case NEWMODE: _swichMode((displayMode_e)request.payload); break;
                case CLOSEPLAYLIST: {
                    dsp.setTextDatum(top_left);
                    player.sendCommand({PR_PLAY, request.payload});
                } break;

                case CLOCK:
                    if (_mode == PLAYER || _mode == SCREENSAVER || _mode == LOST) { _time(request.payload == 1); }
                    break;

                case NEWTITLE:
                    if (_playerWidgetsReady) { _title(); }
                    break;
                case NEWSTATION:
                    if (_playerWidgetsReady) { _station(); }
                    break;
                case NEXTSTATION:
                    if (_mode == NUMBERS) { _drawNextStationNum(request.payload); }
                    break;
                case DRAWPLAYLIST: _drawPlaylist(); break;
                case DRAWINPUTSELECT:
                    if (_mode == INPUTSELECT) {
#    if LVGL_UI_AVAILABLE
                        inputselect_ui::update(inputSelectIndex);
#    else
                        inputSelect_drawScreen(inputSelectIndex);
#    endif
                    }
                    break;
                case DRAWVOL: _volume(); break;
                case MENUMOVE:
                    if (_mode == MENU) {
#    if LVGL_UI_AVAILABLE
                        menu_ui::move(request.payload);
#    endif
                    }
                    break;
                case MENUACTIVATE:
                    if (_mode == MENU) {
#    if LVGL_UI_AVAILABLE
                        menu_ui::activateSelected();
#    endif
                    }
                    break;
                case BTDEVMOVE:
                    if (_mode == BTDEVICES) {
#    if LVGL_BT_UI_AVAILABLE
                        btdevices_ui::move(request.payload);
#    endif
                    }
                    break;
                case BTDEVACTIVATE:
                    if (_mode == BTDEVICES) {
#    if LVGL_BT_UI_AVAILABLE
                        btdevices_ui::activateSelected();
#    endif
                    }
                    break;
                case BTDEVBACK:
#    if LVGL_BT_UI_AVAILABLE
                    if (_mode == BTDEVICES) btdevices_ui::back();
#    endif
                    break;
                case DBITRATE: {
                    if (_mode == PLAYER) { // csak a lejátszás képernyőn frissíti a bitrateWidgetet
                        _channel();
#ifdef USE_BLUETOOTH
                        if (config.getMode() == PM_BLUETOOTH && !config.isClockTTS) {
                            const bool connected = bluetooth.moduleRole() == BT_ROLE_SINK && bluetooth.connected();
                            const char* codec = connected ? bluetooth.inputCodec() : "";
                            const uint32_t rate = connected ? bluetooth.inputReportedCodecSampleRate() : 0;
                            if (_bitratewidget) _bitratewidget->setBluetoothInfo(codec);
                            if (_bitrate) {
                                char rateText[24];
                                char text[48];
                                formatBtSampleRate(rateText, sizeof(rateText), rate);
                                snprintf(text, sizeof(text), "%s %s",
                                         codec[0] && strcmp(codec, "unknown") ? codec : "---", rateText);
                                _bitrate->setText(text);
                            }
                            break;
                        }
#endif
                        char buf[20];
                        snprintf(buf, 20, bitrateFmt, config.station.bitrate);

                        if (_bitrate) { _bitrate->setText(config.station.bitrate == 0 ? "" : buf); }

                        if (_bitratewidget) _bitratewidget->setInfo(config.configFmt, config.station.bitrate);
                    }
                } break;

                case REFRESHNAMEDAY:
                    if (_mode == PLAYER) {
                        if (_namedaywidget) {
                            _namedaywidget->clearNameday();
                        }
                        if (_bitratewidget) _bitratewidget->refresh();
                        if (_namedaywidget && config.store.nameday) _namedaywidget->draw(true);
                    }
                    break;

                case AUDIOINFO:
                    if (_heapbar) {
                        _heapbar->lock(!config.store.audioinfo);
                        _heapbar->setValue(player.inBufferFilled());
                    }
                    break;

                case SHOWVUMETER:
                    if (_vuwidget) {
                        _vuwidget->lock(!config.store.vumeter);
                        _layoutChange(player.isRunning());
                    }
                    break;

                case SWITCHVUMODE: applyVuModeChange(); break;

                case SHOWWEATHER:
                    if (_weather) {
                        // Clear the old text before unlocking, otherwise the last forecast flashes up until the fresh one arrives.
                        if (config.store.showweather) { _weather->setText(LANG::const_getWeather); }
                        _weather->lock(!config.store.showweather);
                    }
                    if (!config.store.showweather) {
#    ifndef HIDE_IP
                        if (_ipbox) { _ipbox->setText(config.ipToStr(WiFi.localIP()), iptxtFmt); }
#    endif
                    }
                    break;

                case NEWWEATHER:
                    if (_weather && timekeeper.weatherBuf) { _weather->setText(timekeeper.weatherBuf); }
                    break;

                case INVALIDATETHEMEWIDGETS: invalidateThemeWidgets(); break;
                case REDRAWSCREEN: _redrawScreen(); break;
                case DSPPANEL: _panelPower(request.payload != 0); break;

                // (MB) update screen
                case UPDPROGRESS: _updProgress(request.payload); break;
                case UPDSTATUS: _updStatus(request.payload); break;

                case BOOTSTRING:
                    if (_bootstring) { _bootstring->setText(config.ssids[request.payload].ssid, LANG::bootstrFmt); }
                    break;

                case BOOTWIFISWITCH:
                    if (_bootstring) { _bootstring->setText("Wi-Fi switching..."); }
                    break;

                case BOOTWIFISCAN:
                    if (_bootstring) { _bootstring->setText("Scanning Wi-Fi..."); }
                    break;

                case WAITFORSD:
                    if (_bootstring) { _bootstring->setText(LANG::const_waitForSD); }
                    break;

                case SDFILEINDEX:
                    if (_mode == SDCHANGE) { _nums->setText(request.payload, "%d"); }
                    break;

                case DSPRSSI:
                    _setRSSI(request.payload);
                    if (_heapbar && config.store.audioinfo) { _heapbar->setValue(player.isRunning() ? player.inBufferFilled() : 0); }
                    _bufWarning(); // (MB)
                    break;

                case PSTART: _layoutChange(true); break;
                case PSTOP: _layoutChange(false); break;
                case DSP_START: _start(); break;

                case NEWIP:
#    ifndef HIDE_IP
                    if (_ipbox) {
                        showSsid = false;
                        networkInfoSwitchStarted = false;
                        if (network.beginReconnect) {
                            _ipbox->setText("WiFi Scan...");
                        } else {
                            _ipbox->setText(config.ipToStr(WiFi.localIP()), iptxtFmt);
                        }
                    }
#    endif
                    break;

                default:
                    break;
                    // check if there are more messages waiting in the Q, in this case break the loop() and go
                    // for another round to evict next message, do not waste time to redraw the screen, etc...
                    if (uxQueueMessagesWaiting(displayQueue)) { return; }
            }
        }
    }

#    ifndef HIDE_IP
    if (_ipbox && config.store.showSsid && !network.beginReconnect && WiFi.status() == WL_CONNECTED) {
        const uint32_t now = millis();
        if (!networkInfoSwitchStarted) {
            lastNetworkInfoSwitchMs = now;
            networkInfoSwitchStarted = true;
        } else if (now - lastNetworkInfoSwitchMs >= 5000) {
            lastNetworkInfoSwitchMs = now;
            showSsid = !showSsid;
            if (showSsid) {
                String ssid = WiFi.SSID();
                _ipbox->setText(ssid.c_str());
            } else {
                _ipbox->setText(config.ipToStr(WiFi.localIP()), iptxtFmt);
            }
        }
    } else {
        networkInfoSwitchStarted = false;
        showSsid = false;
    }
#    endif

    dsp.loop();
} // loop vége

void Display::moveInputSelect(int delta) {
    if (_mode != INPUTSELECT || delta == 0) { return; }
    inputSelectIndex = inputSelect_moveSelection(inputSelect_normalizeSelection(inputSelectIndex), delta);
    putRequest(DRAWINPUTSELECT, inputSelectIndex);
    timekeeper.waitAndReturnPlayer(config.store.stationsListReturnTime);
}

/* (MB) Update screen: title, what is being uploaded, progress bar, percent and a warning.
   No footer (volume, station number): the radio does not play during the update. */
void Display::_updScreen() {
#    ifdef UPD_SCREEN
    const uint16_t bg = config.theme.background;
    if (!_updPage) {
        _updPage = new Page();
        _updTitle = new textBoxWidget(updTitleConf, 32, false, config.theme.meta, config.theme.metabg, config.theme.metabg);
        _updWhat = new textBoxWidget(updWhatConf, 48, false, config.theme.title1, bg, bg);
        _updBar = new SliderWidget(updBarConf, config.theme.digit, bg, 100, config.theme.ip_border);
        _updPct = new textBoxWidget(updPctConf, 16, false, config.theme.clock, bg, bg);
        _updWarn = new textBoxWidget(updWarnConf, 48, false, config.theme.title1, bg, config.theme.vumax);
        if (_metabackground) { _updPage->addWidget(_metabackground); }
        _updPage->addWidget(_updTitle);
        _updPage->addWidget(_updWhat);
        _updPage->addWidget(_updBar);
        _updPage->addWidget(_updPct);
        _updPage->addWidget(_updWarn);
        _pager->addPage(_updPage);
    }
    // texts are set before the page is shown (inactive widgets draw nothing)
    _updTitle->setText(LANG::const_UpdTitle);
    _updWhat->setText(_updTarget == UPD_FILESYSTEM ? LANG::const_UpdFilesystem : LANG::const_UpdFirmware);
    _updPct->setText("0%");
    _updWarn->setText(LANG::const_UpdWarn);
    _updBar->setValue(0);
    _updBar->setColors(config.theme.digit, bg); // resets the bar, so it is drawn from zero
    _updPctShared = _updPctDrawn = -1;
    _pager->setPage(_updPage);
#    endif
}

void Display::_updProgress(int pct) {
#    ifdef UPD_SCREEN
    if (_mode != UPDATING || !_updPage) { return; }
    pct = constrain(pct, 0, 100);
    _updBar->setValue(pct);
    _updPct->setText(pct, "%d%%");
#    endif
}

void Display::_updStatus(int status) {
#    ifdef UPD_SCREEN
    if (status == UPD_FIRMWARE || status == UPD_FILESYSTEM) {
        _updTarget = status;
        // next try after an error: the radio is already in UPDATING mode, so draw the screen again
        if (_mode == UPDATING && _updPage) { _updScreen(); }
        return;
    }
    if (_mode != UPDATING || !_updPage) { return; }
    if (status == UPD_DONE) {
        _updProgress(100);
        _updWhat->setText(LANG::const_UpdDone);
    } else {
        _updWhat->setText(LANG::const_UpdError);
        _updWarn->setText(LANG::const_UpdRetry);
    }
#    endif
}

// (MB) "!" in a white square when the audio buffer runs low.
// Thresholds are in SECONDS of audio (from the station bitrate), not in percent of the buffer: the same buffer
// holds 19 s of a 64k station, but only about 1 s of FLAC. There is also a lower limit in bytes, because the MP3
// decoder goes silent when there is less than about 18 KB in the buffer.
//   - "!" turns on when less than BUFWARN_ON_MS of audio is left (or less than BUFWARN_MIN_BYTES),
//   - it turns off when the buffer is back above BUFWARN_OFF_MS (and above 2 x BUFWARN_MIN_BYTES),
//   - it works only after the buffer reached the "off" level once after the station started (no blinking at start),
//   - the state is reset only when the station changes, not when the same station reconnects.
#    ifndef BUFWARN_ON_MS
#        define BUFWARN_ON_MS 750
#    endif
#    ifndef BUFWARN_OFF_MS
#        define BUFWARN_OFF_MS 1500
#    endif
#    ifndef BUFWARN_MIN_BYTES
#        define BUFWARN_MIN_BYTES 24000
#    endif
void Display::_bufWarning() {
    if (!_bufwarn) { return; }
    static bool     armed = false, shown = false;
    static uint16_t station = 0;

    if (config.lastStation() != station) { // another station: start from scratch
        station = config.lastStation();
        armed = shown = false;
    }
    if (config.isClockTTS) {
        // clock TTS: the short speech stream and the station resume refill the buffer from zero, so hide the "!"
        // and re-arm it only after the buffer has filled up again
        armed = shown = false;
        _bufwarn->setShown(false);
        return;
    }
    if (!player.isRunning()) {
        // stopped or reconnecting: show nothing, but remember that this station was "armed"
        _bufwarn->setShown(false);
        return;
    }
    const uint32_t kbps = config.station.bitrate;
    if (kbps == 0) { // bitrate not known yet: keep the state
        _bufwarn->setShown(shown);
        return;
    }
    const uint32_t bytesPerSec = kbps * 1000 / 8;
    const uint32_t filled = player.inBufferFilled();
    const uint32_t onLevel = max<uint32_t>((uint64_t)bytesPerSec * BUFWARN_ON_MS / 1000, BUFWARN_MIN_BYTES);
    const uint32_t offLevel = max<uint32_t>((uint64_t)bytesPerSec * BUFWARN_OFF_MS / 1000, 2 * BUFWARN_MIN_BYTES);

    if (filled > offLevel) {
        armed = true;
        shown = false;
    } else if (armed && filled < onLevel) {
        shown = true;
    }
    _bufwarn->setShown(shown);
}

void Display::_setRSSI(int rssi) {
    if (_wifiwidget) {
        _wifiwidget->setRSSI(rssi);
        return;
    }
    if (!_rssi) { return; }
#    if RSSI_DIGIT
    _rssi->setText(rssi, rssiFmt);
    return;
#    endif
    char rssiG[3];
    int  rssi_steps[] = {RSSI_STEPS};
    if (rssi >= rssi_steps[0]) { strlcpy(rssiG, "\004\006", 3); }
    if (rssi >= rssi_steps[1] && rssi < rssi_steps[0]) { strlcpy(rssiG, "\004\005", 3); }
    if (rssi >= rssi_steps[2] && rssi < rssi_steps[1]) { strlcpy(rssiG, "\004\002", 3); }
    if (rssi >= rssi_steps[3] && rssi < rssi_steps[2]) { strlcpy(rssiG, "\003\002", 3); }
    if (rssi < rssi_steps[3] || rssi >= 0) { strlcpy(rssiG, "\001\002", 3); }
    _rssi->setText(rssiG);
}

void Display::_station() {
    _channel();
    _meta->setAlign(metaConf.widget.align);
    if (config.station.name[0] == '.') {
        _meta->setText(config.station.name + 1);
    } else {
        _meta->setText(config.station.name);
    }

}

void Display::_channel() {
    if (!_chbox) { return; }
    if (config.getMode() == PM_BLUETOOTH) {
        _chbox->setText("BT-Input");
    } else if (config.getMode() == PM_SDCARD) {
        _chbox->setText(config.lastStation(), "SD:%d");
    } else {
        _chbox->setText(config.lastStation(), config.isDlnaMode() ? "DLNA:%d" : "WEB:%d");
    }
}

char* split(char* str, const char* delim) {
    char* dmp = strstr(str, delim);
    if (dmp == NULL) { return NULL; }
    *dmp = '\0';
    return dmp + strlen(delim);
}

void Display::_title() {
    // Ha üres a title, használja a playlistben tárolt nevet.
    if (strlen(config.station.title) == 0) { strlcpy(config.station.title, config.station.name, sizeof(config.station.title)); }
    if (strlen(config.station.title) > 0) {
        char tmpbuf[strlen(config.station.title) + 1];
        strlcpy(tmpbuf, config.station.title, sizeof(tmpbuf));
        char* stitle = split(tmpbuf, " - ");
        if (stitle && _title2) {
            _title1->setText(tmpbuf);
            _title2->setText(stitle);
        } else {
            _title1->setText(config.station.title);
            if (_title2) { _title2->setText(""); }
        }
    } else {
        _title1->setText("");
        if (_title2) { _title2->setText(""); }
    }
    if (player_on_track_change) { player_on_track_change(); }
    pm.on_track_change();
}

void Display::_time(bool redraw) {
    tm displayTime{};
    network_get_timeinfo_snapshot(&displayTime);

#    if LIGHT_SENSOR != 255
    if (config.store.dspon) {
        config.store.brightness = AUTOBACKLIGHT(analogRead(LIGHT_SENSOR));
        config.setBrightness();
    }
#    endif
    if (config.isScreensaver && displayTime.tm_sec % 60 == 0) {
        const int16_t minTop = TFT_FRAMEWDT;
        const int16_t minLeft = TFT_FRAMEWDT;
        const int16_t maxTop = (int16_t)dsp.height() - (int16_t)_clock->height() - (int16_t)TFT_FRAMEWDT;
        const int16_t maxLeft = (int16_t)dsp.width() - (int16_t)_clock->clockWidth() - (int16_t)TFT_FRAMEWDT;

        uint16_t ft = (uint16_t)max<int16_t>(0, minTop);
        uint16_t lt = (uint16_t)max<int16_t>(0, minLeft);

        if (maxTop > minTop) { ft = static_cast<uint16_t>(random(minTop, maxTop + 1)); }
        if (maxLeft > minLeft) { lt = static_cast<uint16_t>(random(minLeft, maxLeft + 1)); }

        _clock->moveTo({lt, ft, 0}); // Az óra új helyre mozgatása beégés megelőzéshez, képernyőn belül tartva.
    }
    _clock->draw(redraw);
}

void Display::_volume() {
#    ifndef HIDE_VOL
    if (_volwidget) { _volwidget->setVolume(config.store.volume); }
#    endif
    if (_mode == VOL) {
        timekeeper.waitAndReturnPlayer(2);
        _nums->setText(config.store.volume, numtxtFmt);
    }
}

void Display::flip() {
    dsp.flip();
}

void Display::invert() {
    dsp.invert();
}

void Display::setContrast() {}

// Panel sleep/wake commands are sent only by the display task. The web server (async_tcp) and the remote
// (loopTask) used to send them directly while the display task was streaming pixels: LovyanGFX has no lock
// for that, the command landed inside the pixel stream and the panel ended up black or white until power-off.
void Display::_panelPower(bool on) {
#    if defined(DSP_OLED) || BRIGHTNESS_PIN != 255
    // Re-sending SLPOUT/DISPON to an awake panel can disturb its state and stalls the display task.
    if (on != _panelAsleep) { return; }
    dsp.startWrite();
    if (on) {
        dsp.wake();
    } else {
        dsp.sleep();
    }
    dsp.endWrite();
    _panelAsleep = !on;
#    endif
}

bool Display::deepsleep(bool wait) {
#    if defined(DSP_OLED) || BRIGHTNESS_PIN != 255
    if (dspTaskHandle == nullptr || xTaskGetCurrentTaskHandle() == dspTaskHandle) {
        _panelPower(false);
        return true;
    }
    putRequest(DSPPANEL, 0);
    // Before deep sleep: give the display task time to send the command (about 0.3 s), at most 1 s.
    for (uint8_t i = 0; wait && !_panelAsleep && i < 50; i++) { vTaskDelay(pdMS_TO_TICKS(20)); }
    return true;
#    endif
    return false;
}

void Display::wakeup() {
#    if defined(DSP_OLED) || BRIGHTNESS_PIN != 255
    if (dspTaskHandle == nullptr || xTaskGetCurrentTaskHandle() == dspTaskHandle) {
        _panelPower(true);
        return;
    }
    putRequest(DSPPANEL, 1);
#    endif
}

void Display::setBrightnessPercent(uint8_t percent) {
    percent = constrain(percent, 0, 100);
#    if DSP_MODEL == DSP_SSD1322
    uint8_t master = map(percent, 0, 100, 0, 15);
    uint8_t contrast = map(percent, 0, 100, 0, 255);
    dsp.ssd1322_setMasterContrast(master);
    dsp.ssd1322_setContrast(contrast);
#    else
#        if (BRIGHTNESS_PIN != 255)
    analogWrite(BRIGHTNESS_PIN, map(percent, 0, 100, 0, 255));
#        endif
#    endif
}

#    ifdef NAMEDAYS_FILE
void Display::loopNameday(bool force) {
    if (_namedaywidget) { _namedaywidget->draw(force); }
}
#    endif
//============================================================================================================================
#else // !DUMMYDISPLAY
//============================================================================================================================
void Display::init() {
    _createDspTask();
}
void Display::_start() {
    config.setTitle(LANG::const_PlReady);
}

void Display::putRequest(displayRequestType_e type, int payload) {
    if (type == DSP_START) { _start(); }
    if (type == NEWMODE) { mode((displayMode_e)payload); }
}
//============================================================================================================================
#endif // DUMMYDISPLAY
