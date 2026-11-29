#include "btdevices_screen.h"
#if LVGL_BT_UI_AVAILABLE
#include "screen_frame.h"
#include "btdevices_navigation.h"
#include "bt_scan_dialog.h"
#include "../core/bluetooth.h"
#include "../core/bt_display_info.h"
#include "../core/config.h"
#include "../core/display.h"
#include "../displays/display_select.h"
#include "../displays/tools/language.h"
#include <esp_heap_caps.h>

namespace btdevices_ui {
namespace {
constexpr int modeCount = BT_SOURCE_OUTPUT_LOCAL_ONLY + 1;
static_assert(modeCount == navigation::modeCount);
constexpr int addSize = 24;
constexpr int maxDevices = BT_INPUT_PAIRED_MAX_DEVICES;
constexpr int margin = 18;
constexpr int modeGap = 6;
constexpr int cardGap = 8;
constexpr int detailsWidth = 52;
constexpr int dragThreshold = 15;
constexpr uint32_t pollMs = 300;
// Same order as btSourceOutputMode_e.
const char* const modeNames[modeCount] = {"BT", "BT + DAC", "DAC"};

lvgl_ui::ScreenFrame frame;
lv_obj_t* modeBoxes[modeCount] = {};
lv_obj_t* modeLabels[modeCount] = {};
lv_obj_t* rows[maxDevices] = {};
lv_obj_t* names[maxDevices] = {};
lv_obj_t* states[maxDevices] = {};
lv_obj_t* metrics[maxDevices] = {};
lv_obj_t* icons[maxDevices] = {};
lv_obj_t* codecs[maxDevices] = {};
lv_obj_t* details[maxDevices] = {};
lv_obj_t* detailDots[maxDevices][3] = {};
lv_point_precise_t iconPoints[maxDevices][15] = {};
lv_obj_t* emptyLabel = nullptr;
lv_obj_t* track = nullptr;
lv_obj_t* thumb = nullptr;
lv_obj_t* addButton = nullptr;
lv_obj_t* addLabel = nullptr;
lv_obj_t* volumeTrack = nullptr;
lv_obj_t* volumeKnob = nullptr;
lv_obj_t* volumeLabel = nullptr;
lv_obj_t* volumeValue = nullptr;
navigation::VolumeEdit volumeEdit;
int8_t shownVolumeDb = 0;
bool volumeFailed = false;
String navigationFooter;
String volumeFooter;

btDisplayDevice_t devices[maxDevices];
int deviceCount = 0;
bool sinkRole = false;
bool busy = false;
uint8_t outputMode = BT_SOURCE_OUTPUT_LOCAL_AND_BLUETOOTH;
int focus = -1;
int firstRow = 0;
uint32_t fingerprint = 0;
uint32_t lastPollMs = 0;
String shownCodec;
uint32_t shownSampleRate = 0;
theme_t shownTheme = {};

lv_obj_t* dialogOverlay = nullptr;
lv_obj_t* dialogPanel = nullptr;
lv_obj_t* dialogName = nullptr;
lv_obj_t* dialogAddress = nullptr;
lv_obj_t* dialogMessage = nullptr;
lv_obj_t* dialogButtons[2] = {};
lv_obj_t* dialogButtonLabels[2] = {};
char dialogDeviceAddress[13] = {};
bool dialogOpen = false;
bool dialogPending = false;
bool dialogFailed = false;
int dialogFocus = 0;
int dialogX = 0, dialogY = 0, dialogWidth = 0, dialogHeight = 0, dialogButtonHeight = 0;

int rowHeight = 0, modeHeight = 0, rowWidth = 0, modeWidth = 0;
int cardTextTop = 0;
int modeTop = 0, listTop = 0, visibleRows = 1, headerBottom = 0;
int volumeTop = 0, volumeHeight = 0, volumeLeft = 0, volumeWidth = 0;
int16_t pressX = 0, pressY = 0, dragY = 0;
bool dragged = false;
bool pressInDialog = false;
bool pressInScan = false;
bool pressInVolume = false;
bool diagnosticOpen = false;
bool diagnosticFirstTick = false;

void logDisplayDiagnostics(const char* stage) {
    const bool heapValid = heap_caps_check_integrity_all(true);
    const unsigned stackMinimum = uxTaskGetStackHighWaterMark(nullptr);
    constexpr uint32_t internalCaps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    constexpr uint32_t externalCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
    Serial.printf(
        "[BT-DIAG] %s heap=%s stack-min=%u B internal-free=%u largest=%u psram-free=%u largest=%u\n",
        stage, heapValid ? "OK" : "CORRUPT", stackMinimum,
        static_cast<unsigned>(heap_caps_get_free_size(internalCaps)),
        static_cast<unsigned>(heap_caps_get_largest_free_block(internalCaps)),
        static_cast<unsigned>(heap_caps_get_free_size(externalCaps)),
        static_cast<unsigned>(heap_caps_get_largest_free_block(externalCaps)));
    Serial.printf("[BT-DIAG] display depth=%u swap=%u background=%04X meta-bg=%04X clock-bg=%04X\n",
        static_cast<unsigned>(dsp.getColorDepth()), static_cast<unsigned>(dsp.getSwapBytes()),
        static_cast<unsigned>(config.theme.background), static_cast<unsigned>(config.theme.metabg),
        static_cast<unsigned>(config.theme.clockbg));
}

void closeDialog();
void updateDialog();

int focusCount() { return navigation::focusCount(deviceCount); }
// The speaker list is only usable while the radio acts as a Bluetooth source with output enabled.
bool devicesEnabled() { return sinkRole || outputMode != BT_SOURCE_OUTPUT_LOCAL_ONLY; }

const char* currentCodec() {
    return bluetooth.moduleRole() == BT_ROLE_SINK ? bluetooth.inputCodec() : bluetooth.streamCodec();
}

uint32_t currentSampleRate() {
    return bluetooth.moduleRole() == BT_ROLE_SINK
        ? bluetooth.inputReportedCodecSampleRate() : bluetooth.sourceCodecSampleRate();
}

void paintDeviceIcon(int row, uint16_t profile, lv_color_t color) {
    static const int8_t headphones[][2] = {
        {12, 52}, {28, 52}, {28, 82}, {12, 82}, {12, 42}, {18, 24}, {32, 12}, {50, 8}, {68, 12},
        {82, 24}, {88, 42}, {88, 82}, {72, 82}, {72, 52}, {88, 52}
    };
    static const int8_t phone[][2] = {
        {30, 8}, {70, 8}, {76, 14}, {76, 86}, {70, 92}, {30, 92},
        {24, 86}, {24, 14}, {30, 8}
    };
    static const int8_t bluetoothIcon[][2] = {
        {22, 30}, {78, 72}, {50, 95}, {50, 5}, {78, 28}, {22, 70}
    };
    const bool speaker = (profile & 64) && !(profile & 32);
    const bool input = (profile & 32) && !(profile & 64);
    const auto* points = speaker ? headphones : input ? phone : bluetoothIcon;
    const int count = speaker ? 15 : input ? 9 : 6;
    for (int i = 0; i < count; ++i) {
        iconPoints[row][i].x = 2 + points[i][0] * 24 / 100;
        iconPoints[row][i].y = 2 + points[i][1] * 24 / 100;
    }
    lv_line_set_points(icons[row], iconPoints[row], count);
    lv_obj_set_style_line_color(icons[row], color, 0);
}

void keepFocusValid() {
    focus = constrain(focus, navigation::addFocus, focusCount() - 1);
    if (sinkRole && focus > navigation::addFocus && focus < navigation::deviceFocusStart)
        focus = navigation::addFocus;
    if (focus != navigation::volumeFocus || sinkRole) volumeEdit.active = false;
}

void keepFocusVisible() {
    const int maxFirst = max(0, deviceCount - visibleRows);
    const int index = navigation::focusedDevice(focus);
    if (index >= 0) {
        if (index < firstRow) firstRow = index;
        if (index >= firstRow + visibleRows) firstRow = index - visibleRows + 1;
    }
    firstRow = constrain(firstRow, 0, maxFirst);
}

void refreshView(bool followFocus = false) {
    fingerprint = bluetooth.displayFingerprint();
    sinkRole = bluetooth.moduleRole() == BT_ROLE_SINK;
    busy = bluetooth.displayControlsBusy();
    outputMode = bluetooth.sourceOutputMode();
    shownCodec = currentCodec();
    shownSampleRate = currentSampleRate();
    shownTheme = config.theme;
    if (shownVolumeDb != config.store.btSourceTrimDb) volumeFailed = false;
    shownVolumeDb = config.store.btSourceTrimDb;
    frame.refreshTheme();
    lv_obj_set_style_bg_color(frame.view(), lvgl_ui::color(config.theme.bt_background), 0);
    lv_obj_set_style_bg_opa(frame.view(), LV_OPA_COVER, 0);
    deviceCount = 0;
    for (int i = 0; i < maxDevices; ++i) {
        if (!bluetooth.displayPairedDeviceAt(i, devices[deviceCount])) break;
        ++deviceCount;
    }
    keepFocusValid();
    if (followFocus) keepFocusVisible();
    firstRow = constrain(firstRow, 0, max(0, deviceCount - visibleRows));

    const lv_color_t background = lvgl_ui::color(config.theme.background);
    const lv_color_t fill = lvgl_ui::color(config.theme.plcurrentfill);
    const lv_color_t accent = lvgl_ui::color(config.theme.plcurrent);
    const lv_color_t idleCard = lv_color_mix(fill, background, 110);
    const lv_color_t idleText = lvgl_ui::color(config.theme.playlist[0]);
    const lv_color_t cardColor = lvgl_ui::color(config.theme.bt_card);
    const lv_color_t borderColor = lvgl_ui::color(config.theme.bt_border);
    const lv_color_t focusColor = lvgl_ui::color(config.theme.bt_focus);
    const lv_color_t cardText = lvgl_ui::color(config.theme.bt_text);
    const lv_color_t cardMuted = lvgl_ui::color(config.theme.bt_muted);
    const lv_color_t iconColor = lvgl_ui::color(config.theme.bt_icon);

    for (int i = 0; i < modeCount; ++i) {
        const bool active = i == outputMode;
        lv_obj_set_style_opa(modeBoxes[i], sinkRole ? LV_OPA_40 : LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(modeBoxes[i], active ? fill : idleCard, 0);
        lv_obj_set_style_border_color(modeBoxes[i], focusColor, 0);
        lv_obj_set_style_border_opa(modeBoxes[i], navigation::modeFocus(i) == focus ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(modeLabels[i], active ? accent : idleText, 0);
    }

    const bool volumeFocused = focus == navigation::volumeFocus;
    lv_bar_set_value(volumeTrack, navigation::volumeFillLength(shownVolumeDb, volumeWidth, volumeHeight), LV_ANIM_OFF);
    lv_obj_set_pos(volumeKnob, volumeLeft + 2 +
        navigation::volumeKnobOffset(shownVolumeDb, volumeWidth, volumeHeight), volumeTop + 2);
    lv_label_set_text_fmt(volumeValue, "%+d dB", static_cast<int>(shownVolumeDb));
    lv_obj_set_style_opa(volumeTrack, sinkRole ? LV_OPA_40 : LV_OPA_COVER, 0);
    lv_obj_set_style_opa(volumeKnob, sinkRole ? LV_OPA_40 : LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(volumeTrack, cardColor, LV_PART_MAIN);
    lv_obj_set_style_border_color(volumeTrack, volumeFocused ? focusColor : borderColor, LV_PART_MAIN);
    lv_obj_set_style_bg_color(volumeTrack, lvgl_ui::color(config.theme.bt_button), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(volumeKnob, volumeEdit.active
        ? lvgl_ui::color(config.theme.bt_connected) : iconColor, 0);
    lv_obj_set_style_bg_opa(volumeKnob, volumeEdit.active ? LV_OPA_COVER : LV_OPA_60, 0);
    for (lv_obj_t* text : {volumeLabel, volumeValue}) {
        lv_obj_set_style_text_color(text, volumeFocused ? focusColor : cardText, 0);
        lv_obj_set_style_opa(text, sinkRole ? LV_OPA_40 : LV_OPA_COVER, 0);
    }
    lv_label_set_text(frame.footer(), volumeFailed ? LANG::const_BtOperationFailed :
        volumeEdit.active ? volumeFooter.c_str() : navigationFooter.c_str());

    for (int i = 0; i < maxDevices; ++i) {
        const int index = firstRow + i;
        const bool visible = i < visibleRows && index < deviceCount;
        lv_obj_set_hidden(rows[i], !visible);
        if (!visible) continue;
        const btDisplayDevice_t& device = devices[index];
        lv_obj_set_style_opa(rows[i], devicesEnabled() ? LV_OPA_COVER : LV_OPA_40, 0);
        lv_obj_set_style_bg_color(rows[i], cardColor, 0);
        lv_obj_set_style_bg_opa(rows[i], LV_OPA_COVER, 0);
        const bool cardFocused = navigation::deviceFocus(index) == focus;
        lv_obj_set_style_border_color(rows[i], cardFocused ? focusColor : borderColor, 0);
        lv_obj_set_style_border_opa(rows[i], device.connected || cardFocused
            ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(names[i], cardText, 0);
        lv_obj_set_style_text_color(states[i], device.connected
            ? lvgl_ui::color(config.theme.bt_connected) : cardMuted, 0);
        paintDeviceIcon(i, device.profile, iconColor);
        lv_obj_set_style_bg_color(details[i], lvgl_ui::color(config.theme.bt_button), 0);
        lv_obj_set_style_border_color(details[i], focusColor, 0);
        lv_obj_set_style_border_opa(details[i], navigation::deviceFocus(index, true) == focus
            ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        for (auto* dot : detailDots[i]) lv_obj_set_style_bg_color(dot, iconColor, 0);
        lv_label_set_text(names[i], device.name);
        lv_label_set_text(states[i], device.connected ? LANG::const_BtConnected : LANG::const_BtPaired);
        lv_obj_set_width(states[i], LV_SIZE_CONTENT);
        lv_obj_update_layout(states[i]);
        const int textWidth = rowWidth - 56 - detailsWidth;
        const int statusWidth = min(int(lv_obj_get_width(states[i])), textWidth);
        lv_obj_set_width(states[i], statusWidth);
        String statusMetrics;
        if (device.connected && device.rssi > -127 && device.rssi < 0) {
            statusMetrics = " | RSSI " + String(device.rssi) + " dBm";
        }
        if (device.connected && shownSampleRate > 0) {
            char rate[24];
            formatBtSampleRate(rate, sizeof(rate), shownSampleRate);
            statusMetrics += " | ";
            statusMetrics += rate;
        }
        lv_label_set_text(metrics[i], statusMetrics.c_str());
        const int metricsWidth = textWidth - statusWidth;
        lv_obj_set_hidden(metrics[i], metricsWidth <= 0 || statusMetrics.length() == 0);
        lv_obj_set_width(metrics[i], max(1, metricsWidth));
        lv_obj_set_pos(metrics[i], 44 + statusWidth, lv_obj_get_y(states[i]));
        lv_obj_set_style_text_color(metrics[i], cardMuted, 0);
        const bool hasCodec = device.connected && shownCodec.length() > 0 && shownCodec != "unknown";
        lv_obj_set_hidden(codecs[i], !hasCodec);
        int badgeWidth = 0;
        if (hasCodec) {
            lv_label_set_text(codecs[i], shownCodec.c_str());
            lv_obj_set_width(codecs[i], LV_SIZE_CONTENT);
            lv_obj_update_layout(codecs[i]);
            badgeWidth = min(int(lv_obj_get_width(codecs[i])), (rowWidth - 56 - detailsWidth) / 2);
            lv_obj_set_width(codecs[i], badgeWidth);
            lv_obj_set_style_bg_color(codecs[i], lvgl_ui::color(config.theme.bt_codec_bg), 0);
            lv_obj_set_style_text_color(codecs[i], lvgl_ui::color(config.theme.bt_codec_text), 0);
            lv_obj_update_layout(codecs[i]);
            lv_obj_align(codecs[i], LV_ALIGN_TOP_RIGHT, -12 - detailsWidth,
                cardTextTop + lv_font_get_line_height(lvgl_ui::largeFont()) - lv_obj_get_height(codecs[i]));
        }
        lv_obj_set_width(names[i], rowWidth - 56 - detailsWidth - (hasCodec ? badgeWidth + 8 : 0));
    }

    lv_obj_set_hidden(emptyLabel, deviceCount > 0);
    lv_obj_set_style_text_color(emptyLabel, cardMuted, 0);
    const bool scrollable = deviceCount > visibleRows;
    lv_obj_set_hidden(track, !scrollable);
    lv_obj_set_hidden(thumb, !scrollable);
    if (scrollable) {
        const int trackHeight = visibleRows * rowHeight;
        const int thumbHeight = max(8, trackHeight * visibleRows / deviceCount);
        lv_obj_set_size(thumb, 3, thumbHeight);
        lv_obj_set_pos(thumb, dsp.width() - 13,
                       listTop + (trackHeight - thumbHeight) * firstRow / (deviceCount - visibleRows));
        lv_obj_set_style_bg_color(track, cardMuted, 0);
        lv_obj_set_style_bg_color(thumb, borderColor, 0);
    }

    const char* status = busy ? LANG::const_BtBusy : sinkRole ? LANG::const_BtInputMode : "";
    lv_label_set_text(frame.counter(), status);
    lv_obj_align(frame.counter(), LV_ALIGN_TOP_RIGHT, -44, 8);
    lv_obj_set_style_bg_color(addButton, lvgl_ui::color(config.theme.bt_button), 0);
    lv_obj_set_style_border_color(addButton, focusColor, 0);
    lv_obj_set_style_border_opa(addButton, focus == navigation::addFocus ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(addLabel, cardText, 0);
    updateDialog();
}

bool isShown() { return frame.view() && lvgl_ui::active(frame.view()); }

void setOutputMode(uint8_t mode) {
    if (sinkRole || mode == bluetooth.sourceOutputMode()) return;
    if (!bluetooth.setSourceOutputMode(mode, 0)) return;
    config.saveValue(&config.store.btSourceLocalDac, mode);
    bluetooth.publishSourceUiSnapshot(0);
}

void setVolumeDb(int db) {
    if (sinkRole || db == config.store.btSourceTrimDb) return;
    volumeFailed = !bluetooth.setSourceVolumeTrimDb(static_cast<int8_t>(db));
    refreshView();
}

void toggleDevice(int index) {
    if (sinkRole || busy || outputMode == BT_SOURCE_OUTPUT_LOCAL_ONLY || index < 0 || index >= deviceCount) return;
    const btDisplayDevice_t& device = devices[index];
    if (device.connected) {
        bluetooth.disconnectSourceDevice(0);
    } else {
        bluetooth.connectSourceDevice(device.address, 0);
    }
}

void openDetails(int index) {
    if (index < 0 || index >= deviceCount) return;
    strlcpy(dialogDeviceAddress, devices[index].address, sizeof(dialogDeviceAddress));
    lv_label_set_text(dialogName, devices[index].name);
    lv_label_set_text(dialogAddress, dialogDeviceAddress);
    dialogOpen = true;
    dialogPending = dialogFailed = false;
    dialogFocus = 0;
    lv_obj_set_hidden(dialogOverlay, false);
    updateDialog();
}

void activateFocus() {
    if (focus < 0) return;
    volumeFailed = false;
    volumeEdit.activate(focus, sinkRole);
    const int mode = navigation::focusedMode(focus);
    if (mode >= 0) {
        setOutputMode(mode);
    } else if (focus == navigation::addFocus) {
        bt_scan_ui::show();
    } else if (focus >= navigation::deviceFocusStart) {
        if ((focus - navigation::deviceFocusStart) % 2 == 1) {
            openDetails(navigation::focusedDevice(focus));
        } else {
            toggleDevice(navigation::focusedDevice(focus));
        }
    }
    refreshView(true);
}

void moveFocus(int delta) {
    if (bt_scan_ui::active()) {
        bt_scan_ui::move(delta);
        return;
    }
    if (dialogOpen) {
        dialogFocus = ((dialogFocus + delta) % 2 + 2) % 2;
        updateDialog();
        return;
    }
    if (delta == 0) return;
    if (volumeEdit.active && !sinkRole) {
        setVolumeDb(volumeEdit.valueAfterMove(config.store.btSourceTrimDb, delta));
        return;
    }
    focus = navigation::nextControlFocus(focus, delta, deviceCount, sinkRole);
    volumeFailed = false;
    refreshView(true);
}

int modeAt(int x, int y) {
    if (y < modeTop || y >= modeTop + modeHeight) return -1;
    const int offset = x - margin;
    if (offset < 0 || offset >= rowWidth) return -1;
    const int index = offset / (modeWidth + modeGap);
    return index < modeCount && offset - index * (modeWidth + modeGap) < modeWidth ? index : -1;
}

int deviceAt(int x, int y) {
    if (y < listTop || x < margin || x >= margin + rowWidth) return -1;
    const int row = (y - listTop) / rowHeight;
    const int index = firstRow + row;
    const int offset = (y - listTop) % rowHeight;
    return row < visibleRows && index < deviceCount && offset >= 1 &&
        offset < rowHeight - cardGap + 1 ? index : -1;
}

void tap(int x, int y) {
    const auto header = navigation::headerTarget(x, y, dsp.width(), headerBottom);
    if (header == navigation::HeaderTarget::Add) {
        focus = navigation::addFocus;
        activateFocus();
        return;
    }
    if (header == navigation::HeaderTarget::Back) {
        display.putRequest(NEWMODE, MENU);
        return;
    }
    const int mode = modeAt(x, y);
    if (mode >= 0 && !sinkRole) {
        focus = navigation::modeFocus(mode);
        activateFocus();
        return;
    }
    const int device = deviceAt(x, y);
    if (device >= 0) {
        if (x >= margin + rowWidth - detailsWidth) {
            focus = navigation::deviceFocus(device, true);
            activateFocus();
            return;
        }
        focus = navigation::deviceFocus(device);
        activateFocus();
    }
}

int dialogDeviceIndex() {
    for (int i = 0; i < deviceCount; ++i) {
        if (strcasecmp(devices[i].address, dialogDeviceAddress) == 0) return i;
    }
    return -1;
}

void closeDialog() {
    dialogOpen = dialogPending = dialogFailed = false;
    dialogDeviceAddress[0] = '\0';
    if (dialogOverlay) lv_obj_set_hidden(dialogOverlay, true);
}

void updateDialog() {
    if (!dialogOpen) return;
    const int index = dialogDeviceIndex();
    if (index < 0) {
        closeDialog();
        return;
    }
    if (dialogPending && !busy) {
        dialogPending = false;
        dialogFailed = true;
    }
    const bool connected = devices[index].connected;
    const bool disabled = busy || dialogPending || connected;
    lv_label_set_text(dialogMessage, dialogFailed ? LANG::const_BtForgetFailed :
        connected ? LANG::const_BtDisconnectFirst :
        busy || dialogPending ? LANG::const_BtBusy : LANG::const_BtForgetConfirm);
    const lv_color_t text = lvgl_ui::color(config.theme.bt_text);
    lv_obj_set_style_bg_color(dialogPanel, lvgl_ui::color(config.theme.bt_card), 0);
    lv_obj_set_style_border_color(dialogPanel, lvgl_ui::color(config.theme.bt_border), 0);
    lv_obj_set_style_text_color(dialogName, text, 0);
    lv_obj_set_style_text_color(dialogAddress, lvgl_ui::color(config.theme.bt_muted), 0);
    lv_obj_set_style_text_color(dialogMessage, text, 0);
    for (int i = 0; i < 2; ++i) {
        lv_obj_set_style_bg_color(dialogButtons[i], lvgl_ui::color(config.theme.bt_button), 0);
        lv_obj_set_style_border_color(dialogButtons[i], lvgl_ui::color(config.theme.bt_focus), 0);
        lv_obj_set_style_border_opa(dialogButtons[i], i == dialogFocus ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_opa(dialogButtons[i], i == 1 && disabled ? LV_OPA_40 : LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(dialogButtonLabels[i], text, 0);
    }
}

void activateDialog() {
    if (dialogFocus == 0) {
        closeDialog();
        return;
    }
    const int index = dialogDeviceIndex();
    if (index < 0 || busy || dialogPending || devices[index].connected) return;
    dialogFailed = false;
    if (bluetooth.forgetInputPairedDevice(dialogDeviceAddress, 0)) {
        dialogPending = true;
    } else {
        dialogFailed = true;
        Serial.println("[LVGL] Bluetooth pairing deletion rejected");
    }
    refreshView();
}

void dialogTap(int x, int y) {
    if (x < dialogX || x >= dialogX + dialogWidth || y < dialogY || y >= dialogY + dialogHeight) {
        closeDialog();
        return;
    }
    const int buttonTop = dialogY + dialogHeight - dialogButtonHeight - 12;
    if (y < buttonTop || y >= buttonTop + dialogButtonHeight) return;
    const int buttonWidth = (dialogWidth - 36) / 2;
    for (int i = 0; i < 2; ++i) {
        const int left = dialogX + 12 + i * (buttonWidth + 12);
        if (x >= left && x < left + buttonWidth) {
            dialogFocus = i;
            activateDialog();
            return;
        }
    }
}

void drag(int y) {
    const int steps = (dragY - y) / rowHeight;
    if (steps == 0) return;
    firstRow = constrain(firstRow + steps, 0, max(0, deviceCount - visibleRows));
    dragY -= steps * rowHeight;
    refreshView();
}

bool volumeAt(int x, int y) {
    return x >= volumeLeft && x < volumeLeft + volumeWidth &&
        y >= volumeTop - 3 && y < volumeTop + volumeHeight + 3;
}

void dragVolume(int x) {
    if (volumeFailed) return;
    setVolumeDb(navigation::volumeDbAtPosition(x - volumeLeft, volumeWidth, volumeHeight));
}

void screenEvent(lv_event_t* event) {
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_PRESSED) pressInScan = bt_scan_ui::active();
    if (bt_scan_ui::active()) {
        bt_scan_ui::event(event);
        return;
    }
    if (pressInScan && (code == LV_EVENT_PRESSING || code == LV_EVENT_RELEASED)) return;
    if (code == LV_EVENT_KEY) {
        const uint32_t key = lv_event_get_key(event);
        if (key == LV_KEY_LEFT) moveFocus(-1);
        if (key == LV_KEY_RIGHT) moveFocus(1);
        return;
    }
    lv_indev_t* input = lv_indev_active();
    if (!input || lv_indev_get_type(input) != LV_INDEV_TYPE_POINTER) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) {
        pressX = point.x;
        pressY = dragY = point.y;
        dragged = false;
        pressInDialog = dialogOpen;
        pressInVolume = !dialogOpen && !sinkRole && volumeAt(point.x, point.y);
        if (pressInVolume) {
            focus = navigation::volumeFocus;
            volumeEdit.active = true;
            volumeFailed = false;
            refreshView();
            dragVolume(point.x);
        }
    } else if (code == LV_EVENT_PRESSING) {
        if (pressInVolume) {
            if (!sinkRole) dragVolume(point.x);
            return;
        }
        if (abs(point.y - pressY) > dragThreshold) dragged = true;
        if (dragged && !pressInDialog && !dialogOpen && pressY >= listTop) drag(point.y);
    } else if (code == LV_EVENT_RELEASED && pressInVolume) {
        pressInVolume = false;
        volumeEdit.active = false;
        refreshView();
    } else if (code == LV_EVENT_RELEASED && !dragged) {
        if (pressInDialog) {
            if (dialogOpen) dialogTap(pressX, pressY);
        } else if (!dialogOpen) {
            tap(pressX, pressY);
        }
    }
}

lv_obj_t* plain(lv_obj_t* parent) {
    lv_obj_t* obj = lv_obj_create(parent);
    if (!obj) return nullptr;
    lv_obj_remove_style_all(obj);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_clickable(obj, false);
    return obj;
}

lv_obj_t* card(lv_obj_t* parent, int x, int y, int w, int h) {
    lv_obj_t* obj = plain(parent);
    if (!obj) return nullptr;
    lv_obj_set_size(obj, w, h);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_radius(obj, 8, 0);
    lv_obj_set_style_border_width(obj, 2, 0);
    return obj;
}

lv_obj_t* label(lv_obj_t* parent, const lv_font_t* font, int width) {
    lv_obj_t* obj = lv_label_create(parent);
    if (!obj) return nullptr;
    lv_obj_set_clickable(obj, false);
    lv_obj_set_width(obj, width);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_MODE_CLIP);
    return obj;
}

bool fail() {
    Serial.println("[LVGL] Unable to create Bluetooth devices screen");
    frame.clear();
    return false;
}

bool initialize() {
    if (frame.view()) return true;
    const String title = String("< ") + LANG::const_MenuBluetooth;
    if (!lvgl_ui::initialize() || !frame.create(title.c_str(), true, LANG::const_BtConnect, true)) return false;
    const int w = dsp.width(), h = dsp.height();
    const lv_font_t* large = lvgl_ui::largeFont();
    const lv_font_t* small = lvgl_ui::smallFont();
    navigationFooter = lv_label_get_text(frame.footer());
    volumeFooter = String(LANG::const_PlRotate) + ": " + LANG::const_DlgVolume +
        "  \xC2\xB7  " + LANG::const_PlPress + ": " + LANG::const_PlBack;
    modeHeight = lvgl_ui::listRowHeight(7);
    rowHeight = max(2 * modeHeight - 10,
        int(lv_font_get_line_height(large) + lv_font_get_line_height(small)) + 4) + cardGap;
    cardTextTop = (rowHeight - cardGap - 4 - lv_font_get_line_height(large) -
                   lv_font_get_line_height(small)) / 2;
    rowWidth = w - 2 * margin;
    modeWidth = (rowWidth - (modeCount - 1) * modeGap) / modeCount;
    headerBottom = h / 8;
    modeTop = headerBottom + 4;
    volumeHeight = (modeHeight - 2) * 3 / 4;
    volumeTop = modeTop + modeHeight + 6;
    listTop = volumeTop + volumeHeight + 8;
    lv_obj_update_layout(frame.footer());
    const int footerTop = h - 4 - lv_obj_get_height(frame.footer());
    visibleRows = constrain((footerTop - 4 - listTop) / rowHeight, 1, maxDevices);

    addButton = card(frame.view(), w - 12 - addSize, (headerBottom - addSize) / 2, addSize, addSize);
    if (!addButton) return fail();
    lv_obj_set_style_bg_opa(addButton, LV_OPA_COVER, 0);
    addLabel = label(addButton, small, addSize - 4);
    if (!addLabel) return fail();
    lv_label_set_text(addLabel, "+");
    lv_obj_set_style_text_align(addLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(addLabel, LV_ALIGN_CENTER, 0, 0);
    for (int i = 0; i < modeCount; ++i) {
        modeBoxes[i] = card(frame.view(), margin + i * (modeWidth + modeGap), modeTop, modeWidth, modeHeight - 2);
        if (!modeBoxes[i]) return fail();
        lv_obj_set_style_bg_opa(modeBoxes[i], LV_OPA_COVER, 0);
        modeLabels[i] = label(modeBoxes[i], large, modeWidth - 8);
        if (!modeLabels[i]) return fail();
        lv_obj_set_style_text_align(modeLabels[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_text(modeLabels[i], modeNames[i]);
        lv_obj_align(modeLabels[i], LV_ALIGN_CENTER, 0, 0);
    }
    volumeLabel = label(frame.view(), small, LV_SIZE_CONTENT);
    volumeValue = label(frame.view(), small, 3 * lv_font_get_line_height(small) + 8);
    volumeTrack = lv_bar_create(frame.view());
    volumeKnob = plain(frame.view());
    if (!volumeLabel || !volumeValue || !volumeTrack || !volumeKnob) return fail();
    lv_label_set_text(volumeLabel, LANG::const_BtVolume);
    lv_obj_update_layout(volumeLabel);
    const int volumeTextY = volumeTop + (volumeHeight - lv_font_get_line_height(small)) / 2;
    lv_obj_set_pos(volumeLabel, margin, volumeTextY);
    volumeLeft = margin + lv_obj_get_width(volumeLabel) + 8;
    volumeWidth = margin + rowWidth - volumeLeft - lv_obj_get_width(volumeValue) - 8;
    if (volumeWidth <= volumeHeight) {
        Serial.println("[LVGL] Bluetooth volume slider does not fit the display");
        return fail();
    }
    lv_obj_set_pos(volumeValue, volumeLeft + volumeWidth + 8, volumeTextY);
    lv_obj_set_style_text_align(volumeValue, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_remove_style_all(volumeTrack);
    lv_obj_set_clickable(volumeTrack, false);
    lv_obj_set_scrollable(volumeTrack, false);
    lv_obj_set_pos(volumeTrack, volumeLeft, volumeTop);
    lv_obj_set_size(volumeTrack, volumeWidth, volumeHeight);
    lv_bar_set_range(volumeTrack, 0, volumeWidth - 4);
    for (lv_style_selector_t part : {LV_PART_MAIN, LV_PART_INDICATOR}) {
        lv_obj_set_style_radius(volumeTrack, LV_RADIUS_CIRCLE, part);
        lv_obj_set_style_bg_opa(volumeTrack, LV_OPA_COVER, part);
    }
    // The bar range is in inner-track pixels, so the fill end follows the knob.
    lv_obj_set_style_border_width(volumeTrack, 2, LV_PART_MAIN);
    lv_obj_set_style_pad_all(volumeTrack, 2, LV_PART_MAIN);
    lv_obj_set_size(volumeKnob, volumeHeight - 4, volumeHeight - 4);
    lv_obj_set_style_radius(volumeKnob, LV_RADIUS_CIRCLE, 0);
    for (int i = 0; i < maxDevices; ++i) {
        rows[i] = card(frame.view(), margin, listTop + i * rowHeight + 1, rowWidth, rowHeight - cardGap);
        if (!rows[i]) return fail();
        lv_obj_set_style_radius(rows[i], 18, 0);
        lv_obj_set_hidden(rows[i], true);
        names[i] = label(rows[i], large, rowWidth - 56 - detailsWidth);
        states[i] = label(rows[i], small, rowWidth - 56 - detailsWidth);
        metrics[i] = label(rows[i], small, rowWidth - 56 - detailsWidth);
        codecs[i] = label(rows[i], small, rowWidth / 2);
        icons[i] = lv_line_create(rows[i]);
        if (!names[i] || !states[i] || !metrics[i] || !codecs[i] || !icons[i]) return fail();
        lv_obj_set_clickable(icons[i], false);
        lv_obj_set_pos(icons[i], 12, (rowHeight - cardGap - 28) / 2);
        lv_obj_set_style_line_width(icons[i], 2, 0);
        lv_obj_set_style_line_rounded(icons[i], true, 0);
        lv_obj_set_pos(names[i], 44, cardTextTop);
        lv_obj_set_pos(states[i], 44, cardTextTop + lv_font_get_line_height(large));
        lv_obj_set_style_bg_opa(codecs[i], LV_OPA_COVER, 0);
        lv_obj_set_style_radius(codecs[i], 4, 0);
        lv_obj_set_style_pad_hor(codecs[i], 4, 0);
        lv_obj_set_style_text_align(codecs[i], LV_TEXT_ALIGN_CENTER, 0);
        details[i] = plain(rows[i]);
        if (!details[i]) return fail();
        lv_obj_set_size(details[i], 36, 36);
        lv_obj_align(details[i], LV_ALIGN_RIGHT_MID, -10, 0);
        lv_obj_set_style_radius(details[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(details[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(details[i], 2, 0);
        for (int j = 0; j < 3; ++j) {
            detailDots[i][j] = plain(details[i]);
            if (!detailDots[i][j]) return fail();
            lv_obj_set_size(detailDots[i][j], 3, 3);
            lv_obj_set_pos(detailDots[i][j], 14, 7 + j * 7);
            lv_obj_set_style_radius(detailDots[i][j], LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_bg_opa(detailDots[i][j], LV_OPA_COVER, 0);
        }
    }
    emptyLabel = label(frame.view(), large, rowWidth);
    track = plain(frame.view());
    thumb = plain(frame.view());
    if (!emptyLabel || !track || !thumb) return fail();
    lv_obj_set_style_text_align(emptyLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(emptyLabel, LANG::const_BtNoDevices);
    lv_obj_align(emptyLabel, LV_ALIGN_TOP_MID, 0, listTop + rowHeight / 2);
    lv_obj_set_size(track, 3, visibleRows * rowHeight);
    lv_obj_set_pos(track, w - 13, listTop);
    for (lv_obj_t* part : {track, thumb}) lv_obj_set_style_bg_opa(part, LV_OPA_COVER, 0);
    dialogOverlay = plain(frame.view());
    if (!dialogOverlay) return fail();
    lv_obj_set_size(dialogOverlay, w, h);
    lv_obj_set_style_bg_color(dialogOverlay, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(dialogOverlay, LV_OPA_60, 0);
    lv_obj_set_hidden(dialogOverlay, true);
    dialogWidth = min(w - 24, 400);
    dialogButtonHeight = max(34, int(lv_font_get_line_height(small)) + 12);
    dialogHeight = min(h - 24, int(lv_font_get_line_height(large)) +
        4 * int(lv_font_get_line_height(small)) + dialogButtonHeight + 52);
    dialogX = (w - dialogWidth) / 2;
    dialogY = (h - dialogHeight) / 2;
    dialogPanel = card(dialogOverlay, dialogX, dialogY, dialogWidth, dialogHeight);
    if (!dialogPanel) return fail();
    lv_obj_set_style_bg_opa(dialogPanel, LV_OPA_COVER, 0);
    dialogName = label(dialogPanel, large, dialogWidth - 28);
    dialogAddress = label(dialogPanel, small, dialogWidth - 28);
    dialogMessage = label(dialogPanel, small, dialogWidth - 28);
    if (!dialogName || !dialogAddress || !dialogMessage) return fail();
    lv_obj_set_pos(dialogName, 12, 10);
    lv_obj_set_pos(dialogAddress, 12, 16 + lv_font_get_line_height(large));
    lv_obj_set_pos(dialogMessage, 12, 24 + lv_font_get_line_height(large) + lv_font_get_line_height(small));
    lv_label_set_long_mode(dialogMessage, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_height(dialogMessage, 3 * lv_font_get_line_height(small));
    const int buttonWidth = (dialogWidth - 36) / 2;
    for (int i = 0; i < 2; ++i) {
        dialogButtons[i] = card(dialogPanel, 10 + i * (buttonWidth + 12),
            dialogHeight - dialogButtonHeight - 14, buttonWidth, dialogButtonHeight);
        if (!dialogButtons[i]) return fail();
        lv_obj_set_style_bg_opa(dialogButtons[i], LV_OPA_COVER, 0);
        dialogButtonLabels[i] = label(dialogButtons[i], small, buttonWidth - 8);
        if (!dialogButtonLabels[i]) return fail();
        lv_label_set_text(dialogButtonLabels[i], i == 0 ? LANG::prstCancel : LANG::prstDel);
        lv_obj_set_style_text_align(dialogButtonLabels[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(dialogButtonLabels[i], LV_ALIGN_CENTER, 0, 0);
    }
    if (!bt_scan_ui::create(frame.view())) return fail();
    return true;
}

void hideDialogs() {
    volumeEdit.active = false;
    pressInVolume = false;
    closeDialog();
    if (bt_scan_ui::active()) bt_scan_ui::close();
    if (diagnosticOpen) {
        logDisplayDiagnostics("leaving");
        diagnosticOpen = diagnosticFirstTick = false;
    }
}
}

bool show() {
    logDisplayDiagnostics("before-init");
    if (!initialize()) {
        logDisplayDiagnostics("init-failed");
        return false;
    }
    logDisplayDiagnostics("after-init");
    bluetooth.requestDisplayUiRefresh();
    sinkRole = bluetooth.moduleRole() == BT_ROLE_SINK;
    focus = sinkRole ? navigation::addFocus : navigation::modeFocus(bluetooth.sourceOutputMode());
    volumeFailed = false;
    firstRow = 0;
    dragged = false;
    lastPollMs = millis();
    frame.refreshTheme();
    hideDialogs();
    pressInScan = false;
    lvgl_ui::activate(frame.view(), screenEvent, hideDialogs);
    refreshView(true);
    logDisplayDiagnostics("before-render");
    lvgl_ui::refresh();
    logDisplayDiagnostics("after-render");
    diagnosticOpen = diagnosticFirstTick = true;
    return true;
}

void tick() {
    if (!isShown()) return;
    const uint32_t now = millis();
    if (now - lastPollMs < pollMs) return;
    lastPollMs = now;
    if (bluetooth.displayFingerprint() != fingerprint ||
        shownVolumeDb != config.store.btSourceTrimDb ||
        shownCodec != currentCodec() || shownSampleRate != currentSampleRate() ||
        memcmp(&shownTheme, &config.theme, sizeof(shownTheme)) != 0) refreshView();
    bt_scan_ui::update();
    if (diagnosticFirstTick) {
        logDisplayDiagnostics("after-first-tick");
        diagnosticFirstTick = false;
    }
}

void move(int delta) {
    if (isShown()) moveFocus(delta);
}

void activateSelected() {
    if (!isShown()) return;
    if (bt_scan_ui::active()) bt_scan_ui::activateSelected();
    else if (dialogOpen) activateDialog();
    else activateFocus();
}

void back() {
    if (!isShown()) return;
    if (bt_scan_ui::active()) bt_scan_ui::close();
    else if (dialogOpen) closeDialog();
    else if (volumeEdit.active) {
        volumeEdit.active = false;
        refreshView();
    } else display.putRequest(NEWMODE, MENU);
}
}
#endif
