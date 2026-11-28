#include "inputselect_screen.h"
#if LVGL_UI_AVAILABLE
#include "screen_frame.h"
#include "../core/config.h"
#include "../core/display.h"
#include "../core/inputselect.h"
#include "../core/timekeeper.h"
#include "../displays/display_select.h"
#include "../displays/tools/language.h"

namespace inputselect_ui {
namespace {
constexpr int sourceCount = INPUT_BLUETOOTH + 1;
lvgl_ui::ScreenFrame frame;
lv_obj_t* rows[sourceCount] = {};
lv_obj_t* labels[sourceCount] = {};
int rowHeight = 0;
int top = 0;
int16_t pressY = 0;
bool dragged = false;
bool previewing = false;

void screenEvent(lv_event_t* event) {
    lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_KEY) {
        uint32_t key = lv_event_get_key(event);
        if (key == LV_KEY_LEFT) display.moveInputSelect(-1);
        if (key == LV_KEY_RIGHT) display.moveInputSelect(1);
        return;
    }
    lv_indev_t* input = lv_indev_active();
    if (!input || lv_indev_get_type(input) != LV_INDEV_TYPE_POINTER) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) {
        pressY = point.y;
        dragged = false;
        previewing = false;
        int row = (pressY - top) / rowHeight;
        if (pressY >= top && row >= 0 && row < sourceCount &&
            point.x >= 18 && point.x < dsp.width() - 18 &&
            inputSelect_available(static_cast<inputSource_e>(row))) {
            previewing = true;
            update(row);
        }
    } else if (code == LV_EVENT_PRESSING) {
        if (!dragged && abs(point.y - pressY) > 15) {
            dragged = true;
            if (previewing) update(display.inputSelectIndex);
        }
    } else if (code == LV_EVENT_RELEASED && !dragged) {
        int row = (pressY - top) / rowHeight;
        if (pressY < top || row < 0 || row >= sourceCount ||
            point.x < 18 || point.x >= dsp.width() - 18) {
            if (previewing) update(display.inputSelectIndex);
            return;
        }
        const auto source = static_cast<inputSource_e>(row);
        if (inputSelect_available(source)) {
            display.inputSelectIndex = source;
            update(source);
            lvgl_ui::refresh();
            if (config.selectInput(source)) {
                display.putRequest(NEWMODE, PLAYER);
            } else {
                timekeeper.waitAndReturnPlayer(config.store.stationsListReturnTime);
            }
        } else if (previewing) {
            update(display.inputSelectIndex);
        }
    }
}

bool initialize() {
    if (frame.view()) return true;
    if (!lvgl_ui::initialize() || !frame.create(LANG::const_InputSelect, false)) return false;
    int w = dsp.width();
    rowHeight = lvgl_ui::listRowHeight(7);
    top = (dsp.height() - sourceCount * rowHeight) / 2;
    for (int i = 0; i < sourceCount; ++i) {
        rows[i] = lv_obj_create(frame.view());
        if (!rows[i]) {
            Serial.println("[LVGL] Unable to create input selector row");
            frame.clear();
            return false;
        }
        lv_obj_remove_style_all(rows[i]);
        lv_obj_set_size(rows[i], w - 36, rowHeight - 2);
        lv_obj_set_pos(rows[i], 18, top + i * rowHeight + 1);
        lv_obj_set_scrollable(rows[i], false);
        lv_obj_set_clickable(rows[i], false);
        lv_obj_set_style_radius(rows[i], 8, 0);
        labels[i] = lv_label_create(rows[i]);
        if (!labels[i]) {
            Serial.println("[LVGL] Unable to create input selector label");
            frame.clear();
            return false;
        }
        lv_obj_set_width(labels[i], w - 58);
        lv_obj_set_style_text_font(labels[i], lvgl_ui::largeFont(), 0);
        lv_obj_set_style_text_align(labels[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(labels[i], LV_LABEL_LONG_MODE_CLIP);
        lv_obj_align(labels[i], LV_ALIGN_CENTER, 0, 0);
    }
    return true;
}
}

bool show(uint8_t selected) {
    if (!initialize()) return false;
    frame.refreshTheme();
    lvgl_ui::activate(frame.view(), screenEvent);
    update(selected);
    lvgl_ui::refresh();
    return true;
}

void update(uint8_t selected) {
    if (!frame.view() || !lvgl_ui::active(frame.view())) return;
    for (int i = 0; i < sourceCount; ++i) {
        const auto source = static_cast<inputSource_e>(i);
        const bool available = inputSelect_available(source);
        const bool isSelected = available && i == selected;
        lv_obj_set_style_bg_color(rows[i], lvgl_ui::color(config.theme.plcurrentfill), 0);
        lv_obj_set_style_bg_opa(rows[i], isSelected ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(labels[i], lvgl_ui::color(isSelected ? config.theme.plcurrent : config.theme.playlist[0]), 0);
        lv_obj_set_style_text_opa(labels[i], available ? LV_OPA_COVER : LV_OPA_40, 0);
        lv_label_set_text(labels[i], inputSelect_label(source));
        lv_obj_align(labels[i], LV_ALIGN_CENTER, 0, 0);
    }
}
}
#endif
