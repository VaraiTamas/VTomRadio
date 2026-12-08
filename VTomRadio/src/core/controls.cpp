// Módosítva. "vol_step"
#include "Arduino.h"
#include "options.h"
#include "../ui_lvgl/ui_runtime.h"
#include "config.h"
#include "controls.h"

#include "player.h"
#include "display.h"
#include "inputselect.h"
#include "network.h"
#include "netserver.h"
#include "driver/rtc_io.h"
#include "../pluginsManager/pluginsManager.h"
#include "../plugins/backlight/backlight.h"

long encOldPosition = 0;
long enc2OldPosition = 0;
int  lpId = -1;

uint32_t wakeCheckUntil = 0;
bool     waitingForWakeIr = false;

#if IR_PIN != 255
static uint32_t s_lastIrStationSwitchMs = 0;

static inline bool irAllowPlayerStationSwitch() {
    const uint32_t now = millis();
    if ((uint32_t)(now - s_lastIrStationSwitchMs) < 120UL) {
        return false;
    }
    s_lastIrStationSwitchMs = now;
    return true;
}
#endif

static inline void registerUserActivity() {
    config.screensaverTicks = 0;
    config.screensaverPlayingTicks = 0;
#if BRIGHTNESS_PIN != 255
    if (config.store.fadeEnabled) {
        if (backlightPlugin.isDimmed() || backlightPlugin.isFading()) {
            backlightPlugin.wake();
        } else {
            backlightPlugin.activity();
        }
    }
#endif
}

static inline bool hasPrimaryEncoder() {
    return ENC_BTNL != 255 && ENC_BTNR != 255;
}

static inline bool hasSecondaryEncoder() {
    return ENC2_BTNL != 255 && ENC2_BTNR != 255;
}

static inline bool useIndependentEncoders() {
    return hasPrimaryEncoder() && hasSecondaryEncoder() && config.store.encodersIndependent;
}

#if DSP_MODEL == DSP_DUMMY
#    define DUMMYDISPLAY
#endif

#define ISPUSHBUTTONS BTN_LEFT != 255 || BTN_CENTER != 255 || BTN_RIGHT != 255 || ENC_BTNB != 255 || BTN_UP != 255 || BTN_DOWN != 255 || ENC2_BTNB != 255 || BTN_MODE != 255
#if ISPUSHBUTTONS
#    include "../OneButton/OneButton.h"
OneButton         button[]{{BTN_LEFT, true, BTN_INTERNALPULLUP}, {BTN_CENTER, true, BTN_INTERNALPULLUP}, {BTN_RIGHT, true, BTN_INTERNALPULLUP},  {ENC_BTNB, true, ENC_INTERNALPULLUP},
                           {BTN_UP, true, BTN_INTERNALPULLUP},   {BTN_DOWN, true, BTN_INTERNALPULLUP},   {ENC2_BTNB, true, ENC2_INTERNALPULLUP}, {BTN_MODE, true, BTN_INTERNALPULLUP}};
constexpr uint8_t nrOfButtons = sizeof(button) / sizeof(button[0]);
#endif

#if ENC_HALFQUARD == false
#    define ENCODER_STEPS 4
#elif ENC_HALFQUARD == true
#    define ENCODER_STEPS 2
#elif ENC_HALFQUARD == 255
#    define ENCODER_STEPS 1
#endif
#if ENC2_HALFQUARD == false
#    define ENCODER2_STEPS 4
#elif ENC2_HALFQUARD == true
#    define ENCODER2_STEPS 2
#elif ENC2_HALFQUARD == 255
#    define ENCODER2_STEPS 1
#endif

#if (ENC_BTNL != 255 && ENC_BTNR != 255) || (ENC2_BTNL != 255 && ENC2_BTNR != 255)
#    include "../myEncoder/myEncoder.h"
#    if (ENC_BTNL != 255 && ENC_BTNR != 255)
myEncoder encoder = myEncoder(ENC_BTNL, ENC_BTNR, ENCODER_STEPS, ENC_INTERNALPULLUP);
#    endif
#    if (ENC2_BTNL != 255 && ENC2_BTNR != 255)
myEncoder encoder2 = myEncoder(ENC2_BTNL, ENC2_BTNR, ENCODER2_STEPS, ENC2_INTERNALPULLUP);
#    endif
#endif

#if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
#    include "touchscreen.h"
TouchScreen touchscreen;
#endif

#if IR_PIN != 255
#    include "driver/rtc_io.h"
#    include "esp32-hal-rmt.h"
#    include "ir_nec_decoder.h"
uint8_t irVolRepeat = 0;
// NEC repeat frames come every ~108 ms while a button is held, so a short press often produced
// one extra volume step. Repeat frames within this delay after the full code are ignored.
static constexpr uint32_t kIrRepeatDelayMs = 350;
static uint32_t irVolPressMs = 0;

static constexpr uint16_t kIrIdleThresholdUs = 12000;
static constexpr uint8_t kIrNoiseFilterUs = 2;
static_assert(kIrNoiseFilterUs * 80U <= UINT8_MAX, "ESP32-S3 RMT RX filter counts 80 MHz APB cycles, not 1 MHz channel ticks");
static rmt_data_t s_irSymbols[RMT_SYMBOLS_PER_CHANNEL_BLOCK];
static ir_nec::pulse_t s_irPulses[RMT_SYMBOLS_PER_CHANNEL_BLOCK * 2];
static size_t s_irSymbolCount = RMT_SYMBOLS_PER_CHANNEL_BLOCK;
static int s_irRmtPin = -1;
static uint8_t s_irTolerance = 25;
static bool s_irRmtInitialized = false;
static bool s_irRmtArmed = false;

static bool armIrRmtReceiver() {
    s_irSymbolCount = RMT_SYMBOLS_PER_CHANNEL_BLOCK;
    if (!rmtReadAsync(s_irRmtPin, s_irSymbols, &s_irSymbolCount)) {
        s_irRmtArmed = false;
        return false;
    }
    s_irRmtArmed = true;
    return true;
}

static bool beginIrReceiver(uint8_t pin, uint8_t tolerance) {
    s_irTolerance = tolerance > 100 ? 100 : tolerance;
    if (s_irRmtInitialized) {
        if (s_irRmtPin != pin) return false;
        if (s_irRmtArmed) return true;
        return armIrRmtReceiver();
    }

    rtc_gpio_deinit(static_cast<gpio_num_t>(pin));
    if (!rmtInit(pin, RMT_RX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000)) return false;
    s_irRmtPin = pin;
    if (!rmtSetRxMaxThreshold(pin, kIrIdleThresholdUs) ||
        !rmtSetRxMinThreshold(pin, kIrNoiseFilterUs)) {
        rmtDeinit(pin);
        s_irRmtPin = -1;
        return false;
    }

    s_irRmtInitialized = true;
    if (!armIrRmtReceiver()) {
        rmtDeinit(pin);
        s_irRmtInitialized = false;
        s_irRmtPin = -1;
        return false;
    }
    return true;
}

static bool pollIrReceiver(uint64_t& value, bool& repeat) {
    if (!s_irRmtInitialized || !s_irRmtArmed || !rmtReceiveCompleted(s_irRmtPin)) return false;

    size_t pulseCount = 0;
    const size_t symbolCount = s_irSymbolCount <= RMT_SYMBOLS_PER_CHANNEL_BLOCK
                                   ? s_irSymbolCount
                                   : RMT_SYMBOLS_PER_CHANNEL_BLOCK;
    for (size_t i = 0; i < symbolCount; ++i) {
        if (s_irSymbols[i].duration0 != 0 && pulseCount < RMT_SYMBOLS_PER_CHANNEL_BLOCK * 2) {
            s_irPulses[pulseCount++] = {static_cast<uint16_t>(s_irSymbols[i].duration0),
                                        static_cast<uint8_t>(s_irSymbols[i].level0)};
        }
        if (s_irSymbols[i].duration1 != 0 && pulseCount < RMT_SYMBOLS_PER_CHANNEL_BLOCK * 2) {
            s_irPulses[pulseCount++] = {static_cast<uint16_t>(s_irSymbols[i].duration1),
                                        static_cast<uint8_t>(s_irSymbols[i].level1)};
        }
    }

    uint32_t decoded = 0;
    bool isRepeat = false;
    const bool success = ir_nec::decode(s_irPulses, pulseCount, s_irTolerance, decoded, isRepeat);
    if (!armIrRmtReceiver()) {
        log_e("IR RMT receive restart failed");
        rmtDeinit(s_irRmtPin);
        s_irRmtInitialized = false;
        s_irRmtPin = -1;
    }
    if (!success) return false;

    value = decoded;
    repeat = isRepeat;
    return true;
}
#endif

#if ENC_BTNL != 255
void IRAM_ATTR readEncoderISR() {
    if ((SDC_CS == 255 && display.mode() == LOST) || display.mode() == UPDATING) return;
    encoder.readEncoder_ISR();
}
#endif
#if ENC2_BTNL != 255
void IRAM_ATTR readEncoder2ISR() {
    if ((SDC_CS == 255 && display.mode() == LOST) || display.mode() == UPDATING) return;
    encoder2.readEncoder_ISR();
}
#endif

void initControls() {
    Serial.printf("Wake cause: %d\n", esp_sleep_get_wakeup_cause());
    if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {

        Serial.println("Wake from IR");

        waitingForWakeIr = true;
        wakeCheckUntil = millis() + 600;
    }
#if ENC_BTNL != 255
    encoder.begin();
    encoder.setBoundaries(0, 254, true);
    encoder.disableAcceleration();
    encoder.setup(readEncoderISR);
#endif
#if ENC2_BTNL != 255
    encoder2.begin();
    encoder2.setBoundaries(0, 254, true);
    encoder2.disableAcceleration();
    encoder2.setup(readEncoder2ISR);
#endif

#if ISPUSHBUTTONS
    for (int i = 0; i < nrOfButtons; i++) {
        if ((i == 0 && BTN_LEFT == 255) || (i == 1 && BTN_CENTER == 255) || (i == 2 && BTN_RIGHT == 255) || (i == 3 && ENC_BTNB == 255) || (i == 4 && BTN_UP == 255) || (i == 5 && BTN_DOWN == 255) ||
            (i == 6 && ENC2_BTNB == 255) || (i == 7 && BTN_MODE == 255))
            continue;
        button[i].attachClick([](void* p) { onBtnClick((int)p); }, (void*)i);
        button[i].attachDoubleClick([](void* p) { onBtnDoubleClick((int)p); }, (void*)i);
        button[i].attachLongPressStart([](void* p) { onBtnLongPressStart((int)p); }, (void*)i);
        button[i].attachLongPressStop([](void* p) { onBtnLongPressStop((int)p); }, (void*)i);
        button[i].setClickTicks(BTN_CLICK_TICKS);
        button[i].setPressTicks(BTN_PRESS_TICKS);
    }
#endif
#if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
    touchscreen.init(display.width(), display.height());
#endif
#if IR_PIN != 255
    if (!beginIrReceiver(IR_PIN, config.store.irtlp)) log_e("IR RMT receiver initialization failed");
#endif // IR_PIN!=255
}

void loopControls() {
    if (display.mode() == UPDATING || display.mode() == SDCHANGE) return;
    if (SDC_CS == 255 && display.mode() == LOST) return;
    if (ctrls_on_loop) ctrls_on_loop();
#if ENC_BTNL != 255
    encoder1Loop();
#endif
#if ENC2_BTNL != 255
    encoder2Loop();
#endif
#if ISPUSHBUTTONS
    for (unsigned i = 0; i < nrOfButtons; i++) {
        if ((i == 0 && BTN_LEFT == 255) || (i == 1 && BTN_CENTER == 255) || (i == 2 && BTN_RIGHT == 255) || (i == 3 && ENC_BTNB == 255) || (i == 4 && BTN_UP == 255) || (i == 5 && BTN_DOWN == 255) ||
            (i == 6 && ENC2_BTNB == 255))
            continue;
        button[i].tick();
        if (lpId >= 0) {
            if (DSP_MODEL == DSP_DUMMY && (lpId == 4 || lpId == 5)) continue;
            onBtnDuringLongPress(lpId);
        }
    }
#endif
#if IR_PIN != 255
    irLoop();
#endif
}

#if ENC_BTNL != 255 || ENC2_BTNL != 255
void encodersLoop(myEncoder* enc, bool first) {
    if (network.status != CONNECTED && network.status != SDREADY) { return; }
    if (display.mode() == LOST) { return; }
    int8_t delta = enc->encoderChanged();
    if (delta == 0) { return; }
#    if LVGL_UI_AVAILABLE
    if (display.mode() == STATIONS && lvgl_ui::active() && (!useIndependentEncoders() || !first)) {
        lvgl_ui::encoderStep(delta);
        return;
    }
    if (display.mode() == MENU && lvgl_ui::active()) {
        lvgl_ui::encoderStep(delta);
        return;
    }
    if (display.mode() == BTDEVICES && lvgl_ui::active()) {
        lvgl_ui::encoderStep(delta);
        return;
    }
#    endif
#    if !defined(DUMMYDISPLAY)
    if (display.mode() == INPUTSELECT) {
        display.moveInputSelect(delta);
        return;
    }
#    endif
#    if defined(DUMMYDISPLAY)
    // ===== Dummy display =====
    uint8_t btnState = digitalRead(first ? ENC_BTNB : ENC2_BTNB);
    bool    volumeMode = first ? btnState : !btnState;
    if (volumeMode) {
        int nv = config.store.volume + delta;
        if (nv < 0) { nv = 0; }
        if (nv > 21) { nv = 21; }
        player.setVol((uint8_t)nv);
    } else {
        if (delta > 0) {
            player.next();
        } else {
            player.prev();
        }
    }
#    else
    // ==========================================================
    //                TWO INDEPENDENT ENCODERS
    // ==========================================================
    if (useIndependentEncoders()) {
        if (first) {
            if (display.mode() != VOL) { display.putRequest(NEWMODE, VOL); }
            int nv = config.store.volume + delta;
            if (nv < 0) { nv = 0; }
            if (nv > 21) { nv = 21; }
            player.setVol((uint8_t)nv);
            config.screensaverTicks = 0;
        } else {
            if (display.mode() != STATIONS) {
                display.putRequest(NEWMODE, STATIONS);
                return;
            }
            int      step = (delta > 0) ? 1 : -1;
            int      p = display.currentPlItem + step;
            uint16_t cs = config.playlistLength();
            if (p < 1)
                p = cs;
            else if (p > cs)
                p = 1;
            display.currentPlItem = p;
            // putRequest() already coalesces pending DRAWPLAYLIST entries; a full resetQueue()
            // here would also drop unrelated queued updates (mode/title/IP) on every encoder tick.
            display.putRequest(DRAWPLAYLIST, p);
            config.screensaverTicks = 0;
        }
    } else {
    // ==========================================================
    //                  ORIGINAL STANDARD LOGIC
    // ==========================================================
    if (first) {
        controlsEvent(delta > 0, delta);
    } else {
        uint8_t btnState = digitalRead(first ? ENC_BTNB : ENC2_BTNB);
        if (btnState == HIGH && display.mode() == PLAYER) {
            if (config.store.skipPlaylistUpDown) {
                if (delta > 0) {
                    player.next();
                } else {
                    player.prev();
                }
                return;
            }
            display.putRequest(NEWMODE, STATIONS);
            return; // removed blocking wait
        }
        controlsEvent(delta > 0, delta);
    }
    }
#    endif
}
#endif // ENC_BTNL!=255 || ENC2_BTNL!=255

#if ENC_BTNL != 255
void encoder1Loop() {
    encodersLoop(&encoder, true);
}
#endif

#if ENC2_BTNL != 255
void encoder2Loop() {
    encodersLoop(&encoder2, false);
}
#endif

#if IR_PIN != 255
void irBlink() {
    if (REAL_LEDBUILTIN == 255) return;
    if (player.status() == STOPPED) {
        for (uint8_t i = 0; i < 7; i++) {
            digitalWrite(REAL_LEDBUILTIN, !digitalRead(REAL_LEDBUILTIN));
            delay(100);
        }
    }
}

void irNumber(uint8_t num) {
    uint16_t s;
    if (display.numOfNextStation == 0 && num == 0) return;
    if (display.mode() != NUMBERS) { display.putRequest(NEWMODE, NUMBERS); }
    if (display.numOfNextStation > UINT16_MAX / 10) return;
    s = display.numOfNextStation * 10 + num;
    if (s > config.playlistLength()) return;
    display.numOfNextStation = s;
    display.purgeQueuedRequestType(NEXTSTATION);
    display.putRequest(NEXTSTATION, s);
}

void irBackspace() {
    uint16_t s = display.numOfNextStation;
    if (s == 0) {
        display.putRequest(NEWMODE, PLAYER);
        return;
    }
    s = s / 10;
    display.numOfNextStation = s;
    if (display.mode() != NUMBERS) { display.putRequest(NEWMODE, NUMBERS); }
    display.purgeQueuedRequestType(NEXTSTATION);
    if (s > 0) {
        display.putRequest(NEXTSTATION, s);
    } else {
        display.putRequest(NEXTSTATION, 0);
    }
}
/*----- IR wake-up, SETUP() hívja, ha nem POWER kód, akkor visszaaltat. -----*/
void irWakeup() {
    auto wake = esp_sleep_get_wakeup_cause();
    if (wake == ESP_SLEEP_WAKEUP_EXT1) {
        uint64_t mask = esp_sleep_get_ext1_wakeup_status();
        if (mask & (1ULL << IR_PIN)) {
            Serial.println("IR wake → waiting for POWER code");
            if (!beginIrReceiver(IR_PIN, 25)) {
                log_e("IR RMT receiver initialization failed after wake");
                config.doSleepW();
            }
            bool          valid = false;
            unsigned long start = millis();
            unsigned long timeout = 800; // alap ablak
            while (millis() - start < timeout) {
                uint64_t code = 0;
                bool repeat = false;
                if (pollIrReceiver(code, repeat)) {
                    // repeat → csak idő hosszabbítás
                    if (repeat) {
                        timeout = 800;
                        continue;
                    }
                    // csak valódi kódokat vizsgálunk
                    if (isIrPowerCode(static_cast<uint32_t>(code))) {
                        Serial.printf("POWER: 0x%08lX\n", static_cast<uint32_t>(code));
                        valid = true;
                        break;
                    } else {
                        Serial.printf("Not POWER: 0x%08lX\n", static_cast<uint32_t>(code));
                    }
                }
            }
            if (!valid) {
                Serial.println("No POWER → sleep again");
                Serial.flush();
                delay(20);
                config.doSleepW();
            }
            Serial.println("POWER → starting up");
        }
    }
}

/*----- Összehasonlít a 3 tárolt POWER kóddal -----*/
bool isIrPowerCode(uint32_t code) {
    for (int i = 0; i < 3; i++) {
        Serial.printf("Stored[%d]: 0x%08lX\n", i, (uint32_t)config.ircodes.irVals[IR_POWER][i]);
        if (config.ircodes.irVals[IR_POWER][i] == code) { return true; }
    }
    return false;
}

void irLoop() {
    uint64_t irValue = 0;
    bool irRepeat = false;
    if (pollIrReceiver(irValue, irRepeat)) {
        if (irValue < 256) { return; }
        if (netserver.irRecordEnable) {
            IRCommand ircmd;
            while (xQueueReceive(irQueue, &ircmd, 0)) {
                if (ircmd.hasBtnId) {
                    config.irBtnId = ircmd.irBtnId;
                    Serial.printf("controls.cpp--> irLoop--> xQueueReceive: update config.irBtnId: %d \n", config.irBtnId);
                }
                if (ircmd.hasBank) {
                    config.irBankId = ircmd.irBankId;
                    Serial.printf("controls.cpp--> irLoop--> xQueueReceive: update config.irBankId: %d \n", config.irBankId);
                }
            }

            // Do not record protocol repeat frames (e.g. NEC repeat), those are not usable as standalone button codes.
            if (irRepeat || irValue == UINT64_MAX || irValue == 0xFFFFFFFFULL) return;

            Serial.printf("NEC: 0x%08llX\n", irValue);
            Serial.println("-------------------------------");
            config.ircodes.irVals[config.irBtnId][config.irBankId] = irValue;
            // Serial.printf("irLoop run on core: %d\n", xPortGetCoreID());
            Serial.printf("controls.cpp-->irLoop--> irValue: %08llX, config.irBtnId: %d, config.irBankId: %d\n\n", irValue, config.irBtnId, config.irBankId);
            netserver.irToWs("NEC", irValue);
            return;
        }
        if (irRepeat) {
            if (millis() - irVolPressMs < kIrRepeatDelayMs) return; // repeat delay (like keyboard auto-repeat)
            switch (irVolRepeat) {
                case 1: controlsEvent(display.mode() == STATIONS ? false : true); break;

                case 2: controlsEvent(display.mode() == STATIONS ? true : false); break;
            }
            return;
        } else {
            irVolRepeat = 0;
        }
        for (int target = 0; target < IR_BUTTON_COUNT; target++) {
            for (int j = 0; j < 3; j++) {
                if (config.ircodes.irVals[target][j] == irValue) {
                    if (network.status != CONNECTED && network.status != SDREADY && target != IR_MODE) return;
                    if (target != IR_MODE && display.mode() == LOST) return;
                    registerUserActivity();
                    if (display.mode() == SCREENSAVER || display.mode() == SCREENBLANK) {
                        display.putRequest(NEWMODE, PLAYER);
                        return;
                    }
                    switch (target) {
                        case IR_POWER: {
                            Serial.println("IR POWER -> sleep");
                            display.putRequest(NEWMODE, SLEEPING);
                            break;
                        }
                        case IR_PLAY_STOP: {
                            irBlink();
                            if (display.mode() == NUMBERS) {
                                const uint16_t targetStation = display.numOfNextStation;
                                display.purgeQueuedRequestType(NEXTSTATION);
                                display.numOfNextStation = 0;
                                if (targetStation > 0) {
                                    player.sendCommand({PR_PLAY, targetStation});
                                } else {
                                    display.putRequest(NEWMODE, PLAYER);
                                }
                                break;
                            }
                            onBtnClick(1);
                            break;
                        }
                        case IR_BACK: {
                            if (display.mode() == STATIONS || display.mode() == MENU) display.putRequest(NEWMODE, PLAYER);
                            if (display.mode() == BTDEVICES) display.putRequest(BTDEVBACK);
                            if (display.mode() == NUMBERS) irBackspace();
                            break;
                        }
                        case IR_PREV:
                        case IR_NEXT: {
                            const bool previous = target == IR_PREV;
                            const int step = previous ? -1 : 1;
                            const auto mode = display.mode();
                            if (mode == INPUTSELECT) {
                                display.moveInputSelect(-step);
                            } else if (mode == MENU) {
                                display.putRequest(MENUMOVE, step);
                            } else if (mode == BTDEVICES) {
                                display.putRequest(BTDEVMOVE, step);
                            } else if (mode == STATIONS) {
                                controlsEvent(previous);
                            } else if (mode != PLAYER || irAllowPlayerStationSwitch()) {
                                if (previous) player.prev();
                                else player.next();
                            }
                            break;
                        }
                        case IR_LIST: {
                            if (display.mode() == NUMBERS) {
                                display.putRequest(NEWMODE, PLAYER);
                                display.numOfNextStation = 0;
                                break;
                            }
                            display.putRequest(NEWMODE, display.mode() == PLAYER ? STATIONS : PLAYER);
                            break;
                        }
                        case IR_VOLUME_DOWN: {
                            controlsEvent(display.mode() == STATIONS ? true : false);
                            irVolRepeat = 2;
                            irVolPressMs = millis();
                            break;
                        }
                        case IR_VOLUME_UP: {
                            controlsEvent(display.mode() == STATIONS ? false : true);
                            irVolRepeat = 1;
                            irVolPressMs = millis();
                            break;
                        }
                        case IR_MODE: {
                            onBtnClick(EVT_BTNMODE);
                            break;
                        }
                        case IR_MENU: display.putRequest(NEWMODE, MENU); break;
                        case IR_SRC: display.putRequest(NEWMODE, INPUTSELECT); break;
                        case IR_MUTE: { // (MB) mute / unmute
                            if (display.mode() == NUMBERS) {
                                display.numOfNextStation = 0;
                            }
#if !defined(DUMMYDISPLAY)
                            display.putRequest(NEWMODE, VOL);
#endif
                            player.toggleMute();
                            break;
                        }
                        case IR_0: {
                            irNumber(0);
                            break;
                        }
                        case IR_1: {
                            irNumber(1);
                            break;
                        }
                        case IR_2: {
                            irNumber(2);
                            break;
                        }
                        case IR_3: {
                            irNumber(3);
                            break;
                        }
                        case IR_4: {
                            irNumber(4);
                            break;
                        }
                        case IR_5: {
                            irNumber(5);
                            break;
                        }
                        case IR_6: {
                            irNumber(6);
                            break;
                        }
                        case IR_7: {
                            irNumber(7);
                            break;
                        }
                        case IR_8: {
                            irNumber(8);
                            break;
                        }
                        case IR_9: {
                            irNumber(9);
                            break;
                        }

                    } /* switch (target) */
                    return;
                }
            } /* for(int j=0; j<3; j++) */
        }
    }
}
#endif // if IR_PIN!=255

void onBtnLongPressStart(int id) {
    if (display.mode() == BTDEVICES &&
        (id == EVT_BTNCENTER || id == EVT_ENCBTNB || id == EVT_ENC2BTNB)) {
        display.putRequest(BTDEVBACK);
        return;
    }
    switch ((controlEvt_e)id) {
        case EVT_BTNLEFT:
        case EVT_BTNRIGHT:
        case EVT_BTNUP:
        case EVT_BTNDOWN: {
            lpId = id;
            break;
        }
        case EVT_BTNCENTER:
        case EVT_ENCBTNB: {
#if defined(DUMMYDISPLAY)
            break;
#endif
            if (!useIndependentEncoders()) {
                display.putRequest(NEWMODE, display.mode() == PLAYER ? STATIONS : PLAYER);
            }
            break;
        }
        case EVT_ENC2BTNB: {
#if defined(DUMMYDISPLAY)
            break;
#endif
            if (!useIndependentEncoders()) {
                display.putRequest(NEWMODE, display.mode() == PLAYER ? VOL : PLAYER);
            }
            break;
        }
        case EVT_BTNMODE: {
            display.putRequest(NEWMODE, SLEEPING);
            break;
        }
        default: break;
    }
}

void onBtnLongPressStop(int id) {
    switch ((controlEvt_e)id) {
        case EVT_BTNLEFT:
        case EVT_BTNRIGHT:
        case EVT_BTNUP:
        case EVT_BTNDOWN: {
            lpId = -1;
            break;
        }
        case EVT_BTNMODE:
        default: break;
    }
}

unsigned long lpdelay;
boolean       checklpdelay(int m, unsigned long& tstamp) {
    if (millis() - tstamp > m) {
        tstamp = millis();
        return true;
    } else {
        return false;
    }
}

void onBtnDuringLongPress(int id) {
    if (network.status != CONNECTED && network.status != SDREADY) return;
    if (checklpdelay(BTN_LONGPRESS_LOOP_DELAY, lpdelay)) {
        switch ((controlEvt_e)id) {
            case EVT_BTNLEFT: {
                controlsEvent(false);
                break;
            }
            case EVT_BTNRIGHT: {
                controlsEvent(true);
                break;
            }
            case EVT_BTNUP:
            case EVT_BTNDOWN: {
                if (display.mode() == PLAYER) { display.putRequest(NEWMODE, STATIONS); }
                if (display.mode() == STATIONS) { controlsEvent(id == EVT_BTNDOWN); }
                break;
            }
            default: break;
        }
    }
}

void controlsEvent(bool toRight, int8_t volDelta) {
    if (display.mode() == NUMBERS) {
        display.numOfNextStation = 0;
        display.putRequest(NEWMODE, PLAYER);
    }
    if (display.mode() != STATIONS) {
#if !defined(DUMMYDISPLAY)
        Serial.println("controlsEvent: volume change");
        display.putRequest(NEWMODE, VOL); // Hangerő képernyőre vált.
#endif
        if (volDelta != 0) {
            int nv = config.store.volume + volDelta;
            if (nv < 0) nv = 0;
            if (nv > 21) nv = 21;
            player.setVol((uint8_t)nv);
        } else {
            player.stepVol(toRight);
        }
    }
    if (display.mode() == STATIONS) {
        int      p = toRight ? display.currentPlItem + 1 : display.currentPlItem - 1;
        uint16_t cs = config.playlistLength();
        if (p < 1) p = cs;
        if (p > cs) p = 1;
        display.currentPlItem = p;
        // putRequest() already coalesces pending DRAWPLAYLIST entries; a full resetQueue()
        // here would also drop unrelated queued updates (mode/title/IP) on every step.
        display.putRequest(DRAWPLAYLIST, p);
    }
}

void onBtnClick(int id) {
    Serial.printf("onBtnClick id=%d\n", id);
    bool         passBnCenter = (controlEvt_e)id == EVT_BTNCENTER || (controlEvt_e)id == EVT_ENCBTNB || (controlEvt_e)id == EVT_ENC2BTNB;
    controlEvt_e btnid = static_cast<controlEvt_e>(id);
    pm.on_btn_click(btnid);
    if (network.status != CONNECTED && network.status != SDREADY && (controlEvt_e)id != EVT_BTNMODE && !passBnCenter) return;
    registerUserActivity();
    if (display.mode() == MENU) {
        switch (btnid) {
            case EVT_BTNLEFT:
            case EVT_BTNUP: display.putRequest(MENUMOVE, -1); break;
            case EVT_BTNRIGHT:
            case EVT_BTNDOWN: display.putRequest(MENUMOVE, 1); break;
            default: display.putRequest(MENUACTIVATE); break;
        }
        return;
    }
    if (display.mode() == BTDEVICES) {
        switch (btnid) {
            case EVT_BTNLEFT:
            case EVT_BTNUP: display.putRequest(BTDEVMOVE, -1); break;
            case EVT_BTNRIGHT:
            case EVT_BTNDOWN: display.putRequest(BTDEVMOVE, 1); break;
            default: display.putRequest(BTDEVACTIVATE); break;
        }
        return;
    }
    if (display.mode() == INPUTSELECT) {
        display.inputSelectIndex = inputSelect_normalizeSelection(display.inputSelectIndex);
        if (config.selectInput(static_cast<inputSource_e>(display.inputSelectIndex))) {
            display.putRequest(NEWMODE, PLAYER);
        }
        return;
    }
    switch (btnid) {
        case EVT_BTNLEFT: {
            controlsEvent(false);
            break;
        }
        case EVT_BTNCENTER:
        case EVT_ENCBTNB:
        case EVT_ENC2BTNB: {
            if (display.mode() == NUMBERS) {
                display.numOfNextStation = 0;
                display.putRequest(NEWMODE, PLAYER);
            }
            if (display.mode() == PLAYER) { player.toggle(); }
            if (display.mode() == SCREENSAVER || display.mode() == SCREENBLANK) { display.putRequest(NEWMODE, PLAYER); }
            if (display.mode() == STATIONS) {
                display.putRequest(NEWMODE, PLAYER);
                if (config.lastStation() != display.currentPlItem) { display.putRequest(CLOSEPLAYLIST, display.currentPlItem); }
            }
            if (network.status == SOFT_AP || display.mode() == LOST) {
#ifdef USE_SD
                config.changeMode();
#endif
            }
            break;
        }
        case EVT_BTNRIGHT: {
            controlsEvent(true);
            break;
        }
        case EVT_BTNUP:
        case EVT_BTNDOWN: {
            if (DSP_MODEL == DSP_DUMMY) {
                if (id == EVT_BTNUP) {
                    player.next();
                } else {
                    player.prev();
                }
            } else {
                if (display.mode() == PLAYER) {
                    if (config.store.skipPlaylistUpDown || ENC2_BTNL != 255) {
                        if (id == EVT_BTNUP) {
                            player.prev();
                        } else {
                            player.next();
                        }
                    } else {
                        display.putRequest(NEWMODE, STATIONS);
                    }
                }
                if (display.mode() == STATIONS) { controlsEvent(id == EVT_BTNDOWN); }
            }
            break;
        }
#ifdef USE_SD
        case EVT_BTNMODE: {
            config.changeMode();  // <--- Itt történik az üzemmód váltása
            break;
        }
#endif
        default: break;
    }
}

void onBtnDoubleClick(int id) {
    if (display.mode() == MENU) {
        display.putRequest(NEWMODE, PLAYER);
        return;
    }
    if (display.mode() == BTDEVICES) {
        display.putRequest(BTDEVBACK);
        return;
    }
    if (display.mode() == INPUTSELECT) {
#if LVGL_UI_AVAILABLE
        display.putRequest(NEWMODE, MENU);
#else
        display.putRequest(NEWMODE, PLAYER);
#endif
        return;
    }
    if (display.mode() == SCREENSAVER || display.mode() == SCREENBLANK) {
        display.putRequest(NEWMODE, PLAYER);
        return;
    }
    switch ((controlEvt_e)id) {
        case EVT_BTNLEFT: {
            if (display.mode() != PLAYER) return;
            if (network.status != CONNECTED && network.status != SDREADY) return;
            player.prev();
            break;
        }
        case EVT_BTNCENTER:
        case EVT_ENCBTNB:
        case EVT_ENC2BTNB: {  // <--- A 2. encoder gombja (EVT_ENC2BTNB)
#ifndef DUMMYDISPLAY
#    if LVGL_UI_AVAILABLE
            display.putRequest(NEWMODE, MENU);
#    else
            display.putRequest(NEWMODE, INPUTSELECT);
#    endif
#else
            onBtnClick(EVT_BTNMODE);
#endif
            break;
        }
        case EVT_BTNRIGHT: {
            if (display.mode() != PLAYER) return;
            if (network.status != CONNECTED && network.status != SDREADY) return;
            player.next();
            break;
        }
        default: break;
    }
}

void setIRTolerance(uint8_t tl) {
    config.saveValue(&config.store.irtlp, tl);
#if IR_PIN != 255
    s_irTolerance = config.store.irtlp > 100 ? 100 : config.store.irtlp;
#endif
}

/*
void flipTS() {
#if (TS_MODEL != TS_MODEL_UNDEFINED) && (DSP_MODEL != DSP_DUMMY)
    touchscreen.flip();
#endif
}
*/
