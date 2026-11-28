#include "bt_scan_dialog.h"
#if LVGL_BT_UI_AVAILABLE
#include "btdevices_navigation.h"
#include "../core/bluetooth.h"
#include "../core/config.h"
#include "../displays/display_select.h"
#include "../displays/tools/language.h"

namespace bt_scan_ui {
namespace {
constexpr int maxResults = BT_SOURCE_SCAN_MAX_DEVICES;
constexpr int maxRows = 4;
lv_obj_t* overlay = nullptr;
lv_obj_t* panel = nullptr;
lv_obj_t* title = nullptr;
lv_obj_t* status = nullptr;
lv_obj_t* rows[maxRows] = {};
lv_obj_t* names[maxRows] = {};
lv_obj_t* addresses[maxRows] = {};
lv_obj_t* buttons[2] = {};
lv_obj_t* buttonLabels[2] = {};
btDisplayDevice_t results[maxResults];
int resultCount = 0, selected = 0, firstRow = 0, visibleRows = 0;
int x = 0, y = 0, width = 0, height = 0, listTop = 0, rowHeight = 0, buttonTop = 0, buttonHeight = 0;
int pressX = 0, pressY = 0, dragY = 0;
bool open = false, dragged = false, failed = false, awaitingScan = false, awaitingConnection = false;
char targetAddress[13] = {};
uint32_t errorVersion = 0;

bool outputEnabled() {
    return bluetooth.moduleRole() == BT_ROLE_SOURCE &&
        bluetooth.sourceOutputMode() != BT_SOURCE_OUTPUT_LOCAL_ONLY && bluetooth.moduleBluetoothEnabled() != 0;
}

bool canConnect() {
    return outputEnabled() && bluetooth.sourceUiReady() && !bluetooth.displayControlsBusy() &&
        !bluetooth.displayScanPending() && !awaitingConnection;
}

bool canScan() {
    return canConnect() && !bluetooth.connected() && !awaitingScan;
}

bool paired(const char* address) {
    btDisplayDevice_t device;
    for (int i = 0; i < bluetooth.displayPairedDeviceCount(); ++i) {
        if (bluetooth.displayPairedDeviceAt(i, device) && strcasecmp(device.address, address) == 0) return true;
    }
    return false;
}

lv_obj_t* box(lv_obj_t* parent, int bx, int by, int bw, int bh) {
    auto* obj = lv_obj_create(parent);
    if (!obj) return nullptr;
    lv_obj_remove_style_all(obj);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_pos(obj, bx, by);
    lv_obj_set_size(obj, bw, bh);
    lv_obj_set_style_radius(obj, 8, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 2, 0);
    return obj;
}

lv_obj_t* label(lv_obj_t* parent, const lv_font_t* font, int lw) {
    auto* obj = lv_label_create(parent);
    if (!obj) return nullptr;
    lv_obj_set_clickable(obj, false);
    lv_obj_set_width(obj, lw);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_MODE_CLIP);
    return obj;
}
}

bool create(lv_obj_t* parent) {
    const int w = dsp.width(), h = dsp.height();
    const auto* small = lvgl_ui::smallFont();
    const auto* large = lvgl_ui::largeFont();
    width = min(w - 24, 400);
    height = h - 24;
    x = (w - width) / 2;
    y = 12;
    buttonHeight = max(34, int(lv_font_get_line_height(small)) + 12);
    buttonTop = height - buttonHeight - 12;
    listTop = 20 + lv_font_get_line_height(large) + 2 * lv_font_get_line_height(small);
    rowHeight = 2 * lv_font_get_line_height(small) + 8;
    visibleRows = min(maxRows, (buttonTop - 8 - listTop) / rowHeight);
    if (visibleRows < 1) {
        Serial.println("[LVGL] Bluetooth search dialog does not fit the display");
        return false;
    }
    overlay = box(parent, 0, 0, w, h);
    if (!overlay) return false;
    lv_obj_set_style_border_width(overlay, 0, 0);
    lv_obj_set_style_radius(overlay, 0, 0);
    lv_obj_set_style_bg_color(overlay, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(overlay, LV_OPA_60, 0);
    lv_obj_set_hidden(overlay, true);
    panel = box(overlay, x, y, width, height);
    if (!panel) return false;
    title = label(panel, large, width - 28);
    status = label(panel, small, width - 28);
    if (!title || !status) return false;
    lv_label_set_text(title, LANG::const_BtScan);
    lv_obj_set_pos(title, 12, 10);
    lv_obj_set_pos(status, 12, 16 + lv_font_get_line_height(large));
    lv_label_set_long_mode(status, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_height(status, 2 * lv_font_get_line_height(small) + 2);
    for (int i = 0; i < maxRows; ++i) {
        rows[i] = box(panel, 10, listTop - 2 + i * rowHeight, width - 24, rowHeight - 4);
        if (!rows[i]) return false;
        names[i] = label(rows[i], small, width - 44);
        addresses[i] = label(rows[i], small, width - 44);
        if (!names[i] || !addresses[i]) return false;
        lv_obj_set_pos(names[i], 8, 0);
        lv_obj_set_pos(addresses[i], 8, lv_font_get_line_height(small));
        lv_obj_set_hidden(rows[i], true);
    }
    const int buttonWidth = (width - 36) / 2;
    for (int i = 0; i < 2; ++i) {
        buttons[i] = box(panel, 10 + i * (buttonWidth + 12), buttonTop - 2, buttonWidth, buttonHeight);
        if (!buttons[i]) return false;
        buttonLabels[i] = label(buttons[i], small, buttonWidth - 8);
        if (!buttonLabels[i]) return false;
        lv_label_set_text(buttonLabels[i], i == 0 ? LANG::prstCancel : LANG::const_BtScan);
        lv_obj_set_style_text_align(buttonLabels[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(buttonLabels[i], LV_ALIGN_CENTER, 0, 0);
    }
    return true;
}

void show() {
    selected = firstRow = resultCount = 0;
    failed = awaitingConnection = false;
    awaitingScan = bluetooth.displayScanPending();
    targetAddress[0] = '\0';
    errorVersion = bluetooth.displaySourceErrorVersion();
    open = true;
    lv_obj_set_hidden(overlay, false);
    update();
}

void close() {
    open = false;
    lv_obj_set_hidden(overlay, true);
}

bool active() { return open; }

void update() {
    if (!open) return;
    resultCount = 0;
    for (int i = 0; i < bluetooth.displayScanDeviceCount(); ++i) {
        btDisplayDevice_t device;
        if (!bluetooth.displayScanDeviceAt(i, device)) continue;
        if (awaitingConnection && device.connected && strcasecmp(device.address, targetAddress) == 0) {
            close();
            return;
        }
        if (!paired(device.address)) results[resultCount++] = device;
    }
    if ((awaitingScan || awaitingConnection) && bluetooth.displaySourceErrorVersion() != errorVersion) {
        failed = true;
        awaitingScan = awaitingConnection = false;
    }
    if (awaitingScan && !bluetooth.displayScanPending() && !bluetooth.displayControlsBusy()) awaitingScan = false;
    if (awaitingConnection && !bluetooth.displaySourceConnectPending() && !bluetooth.displayControlsBusy()) {
        failed = true;
        awaitingConnection = false;
    }
    selected = constrain(selected, 0, 1 + resultCount);
    firstRow = constrain(firstRow, 0, max(0, resultCount - visibleRows));
    const auto text = lvgl_ui::color(config.theme.bt_text);
    const auto muted = lvgl_ui::color(config.theme.bt_muted);
    const auto focus = lvgl_ui::color(config.theme.bt_focus);
    lv_obj_set_style_bg_color(panel, lvgl_ui::color(config.theme.bt_card), 0);
    lv_obj_set_style_border_color(panel, lvgl_ui::color(config.theme.bt_border), 0);
    lv_obj_set_style_text_color(title, text, 0);
    const char* message = failed ? LANG::const_BtOperationFailed :
        awaitingConnection ? LANG::const_BtConnecting :
        bluetooth.displayScanPending() || awaitingScan ? LANG::const_BtBusy :
        !outputEnabled() || bluetooth.connected() ? LANG::const_BtScanUnavailable :
        bluetooth.displayControlsBusy() || !bluetooth.sourceUiReady() ? LANG::const_BtBusy :
        resultCount == 0 ? LANG::const_BtNoResults : LANG::const_BtConnect;
    lv_label_set_text(status, message);
    lv_obj_set_style_text_color(status, muted, 0);
    for (int i = 0; i < maxRows; ++i) {
        const int index = firstRow + i;
        lv_obj_set_hidden(rows[i], i >= visibleRows || index >= resultCount);
        if (i >= visibleRows || index >= resultCount) continue;
        lv_label_set_text(names[i], results[index].name);
        lv_label_set_text(addresses[i], results[index].address);
        lv_obj_set_style_text_color(names[i], text, 0);
        lv_obj_set_style_text_color(addresses[i], muted, 0);
        lv_obj_set_style_bg_color(rows[i], lvgl_ui::color(config.theme.bt_button), 0);
        lv_obj_set_style_border_color(rows[i], focus, 0);
        lv_obj_set_style_border_opa(rows[i], selected == index + 2 ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_opa(rows[i], canConnect() ? LV_OPA_COVER : LV_OPA_40, 0);
    }
    for (int i = 0; i < 2; ++i) {
        lv_obj_set_style_bg_color(buttons[i], lvgl_ui::color(config.theme.bt_button), 0);
        lv_obj_set_style_border_color(buttons[i], focus, 0);
        lv_obj_set_style_border_opa(buttons[i], selected == i ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(buttonLabels[i], text, 0);
        lv_obj_set_style_opa(buttons[i], i == 1 && !canScan() ? LV_OPA_40 : LV_OPA_COVER, 0);
    }
}

void move(int delta) {
    if (!open) return;
    selected = btdevices_ui::navigation::nextFocus(selected, delta, 0, 2 + resultCount);
    if (selected >= 2) {
        const int index = selected - 2;
        if (index < firstRow) firstRow = index;
        if (index >= firstRow + visibleRows) firstRow = index - visibleRows + 1;
    }
    update();
}

void activateSelected() {
    if (!open) return;
    if (selected == 0) {
        close();
        return;
    }
    if (selected == 1) {
        if (!canScan()) return;
        errorVersion = bluetooth.displaySourceErrorVersion();
        awaitingScan = bluetooth.startSourceScan(BT_SOURCE_SCAN_SECONDS, 0);
        failed = !awaitingScan;
        firstRow = 0;
    } else if (selected - 2 < resultCount && canConnect()) {
        strlcpy(targetAddress, results[selected - 2].address, sizeof(targetAddress));
        errorVersion = bluetooth.displaySourceErrorVersion();
        awaitingConnection = bluetooth.connectSourceDevice(targetAddress, 0);
        failed = !awaitingConnection;
    }
    update();
}

void event(lv_event_t* event) {
    const auto code = lv_event_get_code(event);
    if (code == LV_EVENT_KEY) {
        const auto key = lv_event_get_key(event);
        if (key == LV_KEY_LEFT) move(-1);
        if (key == LV_KEY_RIGHT) move(1);
        return;
    }
    auto* input = lv_indev_active();
    if (!input || lv_indev_get_type(input) != LV_INDEV_TYPE_POINTER) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) {
        pressX = point.x;
        pressY = dragY = point.y;
        dragged = false;
    } else if (code == LV_EVENT_PRESSING) {
        if (abs(point.y - pressY) > 15) dragged = true;
        if (dragged && pressY >= y + listTop && pressY < y + buttonTop - 8) {
            const int steps = (dragY - point.y) / rowHeight;
            firstRow = constrain(firstRow + steps, 0, max(0, resultCount - visibleRows));
            dragY -= steps * rowHeight;
            update();
        }
    } else if (code == LV_EVENT_RELEASED && !dragged) {
        if (pressX < x || pressX >= x + width || pressY < y || pressY >= y + height) {
            close();
        } else if (pressY >= y + buttonTop && pressY < y + buttonTop + buttonHeight) {
            const int buttonWidth = (width - 36) / 2;
            for (int i = 0; i < 2; ++i) {
                const int left = x + 12 + i * (buttonWidth + 12);
                if (pressX >= left && pressX < left + buttonWidth) {
                    selected = i;
                    activateSelected();
                    break;
                }
            }
        } else if (pressX >= x + 12 && pressX < x + width - 12 && pressY >= y + listTop) {
            const int offset = pressY - y - listTop;
            const int row = offset / rowHeight;
            const int index = firstRow + row;
            if (row < visibleRows && index < resultCount && offset % rowHeight < rowHeight - 4) {
                selected = index + 2;
                activateSelected();
            }
        }
    }
}
}
#endif
