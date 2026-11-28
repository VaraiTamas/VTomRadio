#include "ui_config.h"
#if LVGL_UI_AVAILABLE
#include "vlw_font.h"
#include <string.h>

namespace {
uint32_t read32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}
}

VlwFont::~VlwFont() { clear(); }

void VlwFont::clear() {
    lv_free(offsets_);
    offsets_ = nullptr;
    data_ = nullptr;
    count_ = 0;
    font_ = {};
}

bool VlwFont::init(const uint8_t* data) {
    clear();
    if (!data) return false;
    data_ = data;
    count_ = read32(data);
    if (!count_) return false;
    offsets_ = static_cast<uint32_t*>(lv_malloc(count_ * sizeof(uint32_t)));
    if (!offsets_) return false;
    uint32_t offset = 24 + count_ * 28;
    int ascent = int32_t(read32(data + 16));
    int descent = int32_t(read32(data + 20));
    if (ascent < 0) ascent = -ascent;
    if (descent < 0) descent = -descent;
    for (uint32_t i = 0; i < count_; ++i) {
        const uint8_t* entry = data + 24 + i * 28;
        offsets_[i] = offset;
        offset += read32(entry + 4) * read32(entry + 8);
        uint32_t code = read32(entry);
        if (code > 0xff || (code > 0x20 && code < 0xa0 && code != 0x7f)) {
            int height = read32(entry + 4);
            int top = int32_t(read32(entry + 16));
            if (top > ascent && code != 0x3000) ascent = top;
            if (height - top > descent && code != 0x3000) descent = height - top;
        }
    }
    font_.dsc = this;
    font_.get_glyph_dsc = glyph;
    font_.get_glyph_bitmap = bitmap;
    font_.line_height = ascent + descent;
    font_.base_line = descent;
    return true;
}

bool VlwFont::glyph(const lv_font_t* font, lv_font_glyph_dsc_t* out, uint32_t code, uint32_t) {
    const auto* self = static_cast<const VlwFont*>(font->dsc);
    if (code == ' ') {
        out->adv_w = font->line_height * 2 / 7;
        out->box_w = out->box_h = 0;
        out->format = LV_FONT_GLYPH_FORMAT_NONE;
        return true;
    }
    uint32_t lo = 0, hi = self->count_;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (read32(self->data_ + 24 + mid * 28) < code) lo = mid + 1;
        else hi = mid;
    }
    if (lo == self->count_) return false;
    const uint8_t* entry = self->data_ + 24 + lo * 28;
    if (read32(entry) != code) return false;
    out->gid.index = lo;
    out->box_h = read32(entry + 4);
    out->box_w = read32(entry + 8);
    out->adv_w = read32(entry + 12);
    out->ofs_x = int32_t(read32(entry + 20));
    out->ofs_y = int32_t(read32(entry + 16)) - out->box_h;
    out->format = LV_FONT_GLYPH_FORMAT_A8;
    return true;
}

const void* VlwFont::bitmap(lv_font_glyph_dsc_t* glyph, lv_draw_buf_t* buffer) {
    const auto* self = static_cast<const VlwFont*>(glyph->resolved_font->dsc);
    const uint8_t* pixels = self->data_ + self->offsets_[glyph->gid.index];
    if (glyph->req_raw_bitmap) return pixels;
    if (!buffer) return nullptr;
    const uint32_t stride = lv_draw_buf_width_to_stride(glyph->box_w, LV_COLOR_FORMAT_A8);
    for (uint32_t y = 0; y < glyph->box_h; ++y)
        memcpy(buffer->data + y * stride, pixels + y * glyph->box_w, glyph->box_w);
    return buffer;
}
#endif
