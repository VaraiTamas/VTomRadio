#pragma once

#include "ui_runtime.h"

#if LVGL_UI_AVAILABLE
namespace lvgl_ui {
int listRowHeight(int visibleRows);

class ScreenFrame {
public:
    bool create(const char* title, bool withCounter, const char* footerAction = nullptr, bool withBackHint = false);
    void setTitle(const char* title);
    void clear();
    void refreshTheme();
    lv_obj_t* view() const { return view_; }
    lv_obj_t* counter() const { return counter_; }
    lv_obj_t* footer() const { return footer_; }

private:
    lv_obj_t* view_ = nullptr;
    lv_obj_t* title_ = nullptr;
    lv_obj_t* counter_ = nullptr;
    lv_obj_t* line_ = nullptr;
    lv_obj_t* footer_ = nullptr;
};
}
#endif
