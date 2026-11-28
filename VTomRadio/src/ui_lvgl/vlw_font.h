#pragma once

#include <lvgl.h>

class VlwFont {
public:
    ~VlwFont();
    bool init(const uint8_t* data);
    void clear();
    const lv_font_t* font() const { return &font_; }

private:
    const uint8_t* data_ = nullptr;
    uint32_t count_ = 0;
    uint32_t* offsets_ = nullptr;
    lv_font_t font_ = {};
    static bool glyph(const lv_font_t* font, lv_font_glyph_dsc_t* out, uint32_t code, uint32_t next);
    static const void* bitmap(lv_font_glyph_dsc_t* glyph, lv_draw_buf_t* buffer);
};
