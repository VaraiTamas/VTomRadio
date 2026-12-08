#include "screen_capture.h"

#ifdef SCREEN_CAPTURE_AVAILABLE
#include <esp_heap_caps.h>
#include <algorithm>

ScreenCapture screenCapture;

namespace {
class Lock {
  public:
    explicit Lock(SemaphoreHandle_t mutex) : _mutex(mutex) { xSemaphoreTake(_mutex, portMAX_DELAY); }
    ~Lock() { xSemaphoreGive(_mutex); }

  private:
    SemaphoreHandle_t _mutex;
};

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
}

bool ScreenCapture::start(uint16_t width, uint16_t height) {
    if (!_mutex) _mutex = xSemaphoreCreateMutex();
    if (!_mutex || !width || !height) return false;
    Lock lock(_mutex);
    touch();
    if (_enabled) {
        if (width == _width && height == _height) return true;
        _enabled = false; // rotation changed: reallocate for the new size
        heap_caps_free(_frame);
        free(_row);
        _frame = nullptr;
        _row = nullptr;
    }
    size_t pixels = static_cast<size_t>(width) * height;
    _frame = static_cast<uint16_t*>(heap_caps_calloc(pixels, sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    // Row buffer holds one line in the widest (3 byte) panel format.
    _row = static_cast<uint8_t*>(malloc(static_cast<size_t>(std::max(width, height)) * 4 + 8));
    if (!_frame || !_row) {
        heap_caps_free(_frame);
        free(_row);
        _frame = nullptr;
        _row = nullptr;
        return false;
    }
    _width = width;
    _height = height;
    _xs = _cx = 0;
    _xe = width - 1;
    _ys = _cy = 0;
    _ye = height - 1;
    _enabled = true;
    return true;
}

void ScreenCapture::stop() {
    if (!_mutex) return;
    Lock lock(_mutex);
    _enabled = false;
    heap_caps_free(_frame);
    free(_row);
    _frame = nullptr;
    _row = nullptr;
}

std::shared_ptr<uint8_t> ScreenCapture::snapshot(size_t& bytes) {
    bytes = 0;
    if (!_mutex) return nullptr;
    Lock lock(_mutex);
    if (!_enabled) return nullptr;
    // Run-length encoded as [RGB565 little endian][run length 1..255]: UI screens are mostly flat colour,
    // so the transfer over WiFi shrinks to a fraction of the raw frame.
    size_t pixels = static_cast<size_t>(_width) * _height;
    uint8_t* out = static_cast<uint8_t*>(heap_caps_malloc(pixels * 3, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!out) return nullptr;
    size_t pos = 0;
    for (size_t i = 0; i < pixels;) {
        uint16_t value = _frame[i];
        size_t run = 1;
        while (run < 255 && i + run < pixels && _frame[i + run] == value) run++;
        out[pos++] = value & 0xFF;
        out[pos++] = value >> 8;
        out[pos++] = run;
        i += run;
    }
    if (uint8_t* shrunk = static_cast<uint8_t*>(heap_caps_realloc(out, pos, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT))) out = shrunk;
    bytes = pos;
    return std::shared_ptr<uint8_t>(out, [](uint8_t* p) { heap_caps_free(p); });
}

uint16_t ScreenCapture::fromRaw(uint32_t raw, uint8_t bits) {
    if (bits <= 16) return static_cast<uint16_t>((raw << 8) | ((raw >> 8) & 0xFF)); // swapped RGB565
    return rgb565(raw, raw >> 8, raw >> 16);
}

uint16_t ScreenCapture::fromBytes(const uint8_t* src, uint8_t bits) {
    if (bits <= 16) return static_cast<uint16_t>((src[0] << 8) | src[1]);
    return rgb565(src[0], src[1], src[2]);
}

void ScreenCapture::put(int32_t x, int32_t y, int32_t count, const uint8_t* src, uint8_t bits) {
    if (y < 0 || y >= _height) return;
    size_t step = bits <= 16 ? 2 : 3;
    uint16_t* line = _frame + static_cast<size_t>(y) * _width;
    for (int32_t i = 0; i < count; i++, src += step) {
        int32_t px = x + i;
        if (px >= 0 && px < _width) line[px] = fromBytes(src, bits);
    }
}

void ScreenCapture::putColor(int32_t x, int32_t y, int32_t count, uint16_t color) {
    if (y < 0 || y >= _height) return;
    int32_t first = std::max<int32_t>(x, 0);
    int32_t last = std::min<int32_t>(x + count, _width);
    uint16_t* line = _frame + static_cast<size_t>(y) * _width;
    for (int32_t px = first; px < last; px++) line[px] = color;
}

void ScreenCapture::setWindow(uint16_t xs, uint16_t ys, uint16_t xe, uint16_t ye) {
    if (!_mutex) return;
    Lock lock(_mutex);
    _xs = _cx = xs;
    _xe = xe;
    _ys = _cy = ys;
    _ye = ye;
}

void ScreenCapture::pixel(uint16_t x, uint16_t y, uint32_t raw, uint8_t bits) {
    if (!_mutex) return;
    Lock lock(_mutex);
    if (_enabled) putColor(x, y, 1, fromRaw(raw, bits));
}

void ScreenCapture::fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t raw, uint8_t bits) {
    if (!_mutex) return;
    Lock lock(_mutex);
    if (!_enabled) return;
    uint16_t color = fromRaw(raw, bits);
    for (uint16_t row = 0; row < h; row++) putColor(x, y + row, w, color);
}

void ScreenCapture::block(uint32_t raw, uint32_t len, uint8_t bits) {
    if (!_mutex) return;
    Lock lock(_mutex);
    if (!_enabled) return;
    uint16_t color = fromRaw(raw, bits);
    while (len) {
        uint32_t n = std::min<uint32_t>(len, _xe - _cx + 1);
        putColor(_cx, _cy, n, color);
        len -= n;
        _cx += n;
        if (_cx > _xe) {
            _cx = _xs;
            if (++_cy > _ye) _cy = _ys;
        }
    }
}

void ScreenCapture::pixels(const lgfx::pixelcopy_t* param, uint32_t len) {
    if (!_mutex) return;
    Lock lock(_mutex);
    if (!_enabled) return;
    lgfx::pixelcopy_t copy = *param; // converting advances the source position; the panel must still see the original
    uint8_t bits = copy.dst_bits;
    size_t step = bits <= 16 ? 2 : 3;
    const uint8_t* raw = static_cast<const uint8_t*>(copy.src_data);
    while (len) {
        uint32_t n = std::min<uint32_t>(len, _xe - _cx + 1);
        if (copy.no_convert) {
            put(_cx, _cy, n, raw, bits);
            raw += n * step;
        } else {
            copy.fp_copy(_row, 0, n, &copy);
            put(_cx, _cy, n, _row, bits);
        }
        len -= n;
        _cx += n;
        if (_cx > _xe) {
            _cx = _xs;
            if (++_cy > _ye) _cy = _ys;
        }
    }
}

void ScreenCapture::image(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const lgfx::pixelcopy_t* param) {
    if (!_mutex) return;
    Lock lock(_mutex);
    if (!_enabled || w > std::max(_width, _height)) return;
    lgfx::pixelcopy_t copy = *param;
    uint8_t bits = copy.dst_bits;
    size_t step = bits <= 16 ? 2 : 3;
    auto srcX = copy.src_x;

    if (copy.transp != lgfx::pixelcopy_t::NON_TRANSP) {
        for (uint16_t row = 0; row < h; row++) {
            uint32_t i = 0;
            while (w != (i = copy.fp_skip(i, w, &copy))) {
                int32_t len = copy.fp_copy(_row, 0, w - i, &copy);
                if (len <= 0) break;
                put(x + i, y + row, len, _row, bits);
                if (w == (i += len)) break;
            }
            copy.src_x = srcX;
            copy.src_y++;
        }
        return;
    }

    if (copy.no_convert) {
        const uint8_t* src = static_cast<const uint8_t*>(copy.src_data) + (srcX + static_cast<size_t>(copy.src_y) * copy.src_bitwidth) * step;
        for (uint16_t row = 0; row < h; row++, src += copy.src_bitwidth * step) put(x, y + row, w, src, bits);
        return;
    }

    for (uint16_t row = 0; row < h; row++) {
        if (row) {
            copy.src_x = srcX;
            copy.src_y++;
        }
        copy.fp_copy(_row, 0, w, &copy);
        put(x, y + row, w, _row, bits);
    }
}
#endif
