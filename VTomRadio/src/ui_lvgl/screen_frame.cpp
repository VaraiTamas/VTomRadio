#include "screen_frame.h"
#if LVGL_UI_AVAILABLE
#include "../core/config.h"
#include "../displays/display_select.h"
#include "../displays/tools/language.h"

namespace lvgl_ui {
int listRowHeight(int visibleRows) {
    return (dsp.height() - 2 * (dsp.height() / 8)) / visibleRows;
}

bool ScreenFrame::create(const char* title, bool withCounter, const char* footerAction, bool withBackHint) {
    view_ = lv_obj_create(root());
    if (!view_) {
        Serial.println("[LVGL] Unable to create screen view");
        return false;
    }
    lv_obj_remove_style_all(view_);
    lv_obj_set_size(view_, dsp.width(), dsp.height());
    lv_obj_set_pos(view_, 0, 0);
    lv_obj_set_scrollable(view_, false);
    lv_obj_set_clickable(view_, false);
    lv_obj_set_hidden(view_, true);

    title_ = lv_label_create(view_);
    if (withCounter) counter_ = lv_label_create(view_);
    line_ = lv_obj_create(view_);
    footer_ = lv_label_create(view_);
    if (!title_ || (withCounter && !counter_) || !line_ || !footer_) {
        Serial.println("[LVGL] Unable to create screen header or footer");
        clear();
        return false;
    }
    lv_obj_set_style_text_font(title_, largeFont(), 0);
    lv_label_set_text(title_, title);
    lv_obj_align(title_, LV_ALIGN_TOP_LEFT, 12, 4);
    if (counter_) {
        lv_obj_set_style_text_font(counter_, smallFont(), 0);
        lv_obj_align(counter_, LV_ALIGN_TOP_RIGHT, -12, 8);
    }
    lv_obj_remove_style_all(line_);
    lv_obj_set_size(line_, dsp.width() - 24, 1);
    lv_obj_set_pos(line_, 12, dsp.height() / 8 - 2);
    lv_obj_set_style_bg_opa(line_, LV_OPA_COVER, 0);
    lv_obj_set_clickable(line_, false);
    String footer = String(LANG::const_PlRotate) + ": " + LANG::const_PlSelect +
                    "  ·  " + LANG::const_PlPress + ": " + (footerAction ? footerAction : LANG::const_PlPlay);
    lv_obj_set_style_text_font(footer_, smallFont(), 0);
    if (withBackHint) {
        footer += String("  ·  ") + LANG::const_PlHold + ": " + LANG::const_PlBack;
        lv_obj_set_width(footer_, dsp.width() - 24);
        lv_label_set_long_mode(footer_, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_align(footer_, LV_TEXT_ALIGN_CENTER, 0);
    }
    lv_label_set_text(footer_, footer.c_str());
    lv_obj_align(footer_, LV_ALIGN_BOTTOM_MID, 0, -4);
    refreshTheme();
    return true;
}

void ScreenFrame::setTitle(const char* title) {
    if (title_ && strcmp(lv_label_get_text(title_), title) != 0) lv_label_set_text(title_, title);
}

void ScreenFrame::clear() {
    if (view_) lv_obj_delete(view_);
    view_ = title_ = counter_ = line_ = footer_ = nullptr;
}

void ScreenFrame::refreshTheme() {
    lv_obj_set_style_text_color(title_, color(config.theme.plheader), 0);
    if (counter_) lv_obj_set_style_text_color(counter_, color(config.theme.plheader), 0);
    lv_obj_set_style_bg_color(line_, color(config.theme.headerline), 0);
    lv_obj_set_style_text_color(footer_, color(config.theme.plfooter), 0);
}
}
#endif
