#pragma once

#include "../../core/options.h"

#if DSP_MODEL == DSP_ST7796 || DSP_MODEL == DSP_ILI9488 || DSP_MODEL == DSP_ILI9486 || DSP_MODEL == DSP_ILI9341 || DSP_MODEL == DSP_ST7789
#define SCREEN_CAPTURE_AVAILABLE 1

#include <LovyanGFX.hpp>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <memory>

// On-demand mirror of everything written to the TFT panel, kept as an RGB565 frame buffer in PSRAM.
// Nothing is allocated and the panel hooks cost a single flag check until start() is called.
class ScreenCapture {
  public:
    bool start(uint16_t width, uint16_t height);
    void stop();
    bool enabled() const { return _enabled; }
    uint16_t width() const { return _width; }
    uint16_t height() const { return _height; }
    size_t frameBytes() const { return static_cast<size_t>(_width) * _height * sizeof(uint16_t); }
    void touch() { _lastUse = millis(); }
    bool idleFor(uint32_t ms) const { return _enabled && millis() - _lastUse > ms; }
    // Consistent, run-length encoded copy of the frame buffer; the live buffer keeps changing while a response is being sent.
    std::shared_ptr<uint8_t> snapshot(size_t& bytes);

    void setWindow(uint16_t xs, uint16_t ys, uint16_t xe, uint16_t ye);
    void pixel(uint16_t x, uint16_t y, uint32_t raw, uint8_t bits);
    void fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t raw, uint8_t bits);
    void block(uint32_t raw, uint32_t len, uint8_t bits);
    void pixels(const lgfx::pixelcopy_t* param, uint32_t len);
    void image(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const lgfx::pixelcopy_t* param);

  private:
    volatile bool _enabled = false;
    volatile uint32_t _lastUse = 0;
    SemaphoreHandle_t _mutex = nullptr;
    uint16_t* _frame = nullptr;
    uint8_t* _row = nullptr;
    uint16_t _width = 0;
    uint16_t _height = 0;
    uint16_t _xs = 0, _xe = 0, _ys = 0, _ye = 0, _cx = 0, _cy = 0;

    static uint16_t fromRaw(uint32_t raw, uint8_t bits);
    static uint16_t fromBytes(const uint8_t* src, uint8_t bits);
    void put(int32_t x, int32_t y, int32_t count, const uint8_t* src, uint8_t bits);
    void putColor(int32_t x, int32_t y, int32_t count, uint16_t color);
};

extern ScreenCapture screenCapture;

template <typename TPanel>
class CapturePanel : public TPanel {
    bool _nested = false;

  protected:
    // Without a reset pin (TFT_RST -1) LovyanGFX never resets the panel, so a software restart of the radio
    // could not repair a panel left in a wrong state (white or black screen until power-off).
    // Software reset (SWRESET) first, then the panel's own init lists.
    const uint8_t* getInitCommands(uint8_t listno) const override {
        static constexpr uint8_t swreset[] = {0x01, 0 + TPanel::CMD_INIT_DELAY, 150, 0xFF, 0xFF};
        if (this->_cfg.pin_rst >= 0) { return TPanel::getInitCommands(listno); }
        if (listno == 0) { return swreset; }
        return TPanel::getInitCommands(listno - 1);
    }

  public:
    void setWindow(uint_fast16_t xs, uint_fast16_t ys, uint_fast16_t xe, uint_fast16_t ye) override {
        if (screenCapture.enabled() && !_nested) screenCapture.setWindow(xs, ys, xe, ye);
        TPanel::setWindow(xs, ys, xe, ye);
    }
    void drawPixelPreclipped(uint_fast16_t x, uint_fast16_t y, uint32_t rawcolor) override {
        if (screenCapture.enabled()) screenCapture.pixel(x, y, rawcolor, this->_write_bits);
        TPanel::drawPixelPreclipped(x, y, rawcolor);
    }
    void writeFillRectPreclipped(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, uint32_t rawcolor) override {
        if (screenCapture.enabled()) screenCapture.fill(x, y, w, h, rawcolor, this->_write_bits);
        TPanel::writeFillRectPreclipped(x, y, w, h, rawcolor);
    }
    void writeBlock(uint32_t rawcolor, uint32_t len) override {
        if (screenCapture.enabled() && !_nested) screenCapture.block(rawcolor, len, this->_write_bits);
        TPanel::writeBlock(rawcolor, len);
    }
    void writePixels(lgfx::pixelcopy_t* param, uint32_t len, bool use_dma) override {
        if (screenCapture.enabled() && !_nested) screenCapture.pixels(param, len);
        TPanel::writePixels(param, len, use_dma);
    }
    void writeImage(uint_fast16_t x, uint_fast16_t y, uint_fast16_t w, uint_fast16_t h, lgfx::pixelcopy_t* param, bool use_dma) override {
        if (!screenCapture.enabled()) {
            TPanel::writeImage(x, y, w, h, param, use_dma);
            return;
        }
        screenCapture.image(x, y, w, h, param);
        // The base implementation calls setWindow/writePixels itself; they must not be captured twice.
        _nested = true;
        TPanel::writeImage(x, y, w, h, param, use_dma);
        _nested = false;
    }
};
#endif
