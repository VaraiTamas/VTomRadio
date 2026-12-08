#pragma once

#include <LovyanGFX.hpp>

// Default panel invert = true (required by ILI9488/ST7796).
// Override to false in the display header before including this file
// for panels that do not need hardware-level colour inversion (e.g. ILI9341).
#ifndef LGFX_PANEL_INVERT
#  define LGFX_PANEL_INVERT true
#endif

#include "../../core/options.h"
#include "screen_capture.h"

// Default SPI clocks for LovyanGFX bus.
// Keep known-good defaults; override in myoptions.h when tuning signal integrity.
#ifndef LGFX_LCD_FREQ_WRITE
#  define LGFX_LCD_FREQ_WRITE 40000000 //24, 26, 28, 30, 32, 36 MHz értékeket is (Hz-ben megadva)
#endif

#ifndef LGFX_LCD_FREQ_READ
#  define LGFX_LCD_FREQ_READ 16000000
#endif

#ifndef LGFX_TOUCH_SPI_FREQ
#  define LGFX_TOUCH_SPI_FREQ 2500000
#endif

#if TS_MODEL == TS_MODEL_AXS15231B
#include "touch_axs15231b.h"
#endif

template <typename TPanel>
class LGFX_Base : public lgfx::LGFX_Device {
  CapturePanel<TPanel> _panel;
  lgfx::Bus_SPI _bus;

#if TS_MODEL == TS_MODEL_XPT2046
  lgfx::Touch_XPT2046 _touch;
#elif TS_MODEL == TS_MODEL_GT911
  lgfx::Touch_GT911 _touch;
#elif TS_MODEL == TS_MODEL_FT6X36
  lgfx::Touch_FT5x06 _touch;
#elif TS_MODEL == TS_MODEL_AXS15231B
  lgfx::Touch_AXS15231B _touch;
#endif

  const int16_t _panelWidth;
  const int16_t _panelHeight;
  const uint8_t _rotationOffset;

  template <typename TCfg>
  void applySpiHost(TCfg& cfg) {
    cfg.spi_host = static_cast<decltype(cfg.spi_host)>(LGFX_LCD_SPI_HOST);
  }

  void configureBus() {
    auto cfg = _bus.config();
    applySpiHost(cfg);
    cfg.pin_sclk = 12;
    cfg.pin_mosi = 11;
#if TS_MODEL == TS_MODEL_XPT2046 || SDC_CS != 255
    // A 13-as láb az XPT2046 touch és/vagy az SD kártya MISO-ja. Az SD a kijelzővel ugyanazt az SPI perifériát
    // használja, ezért a MISO-t a kijelző busznak is be kell kötnie, különben az SD olvasás hibázik.
    cfg.pin_miso = 13;
#else
    cfg.pin_miso = -1;
#endif
    cfg.use_lock = true;
    cfg.pin_dc = TFT_DC;
    cfg.freq_write = LGFX_LCD_FREQ_WRITE;
    cfg.freq_read = LGFX_LCD_FREQ_READ;
    _bus.config(cfg);
    _panel.setBus(&_bus);
  }

  void configurePanel() {
    auto cfg = _panel.config();
    cfg.pin_cs = TFT_CS;
    cfg.pin_rst = TFT_RST;
    cfg.panel_width = _panelWidth;
    cfg.panel_height = _panelHeight;
    cfg.offset_rotation = _rotationOffset;
    cfg.invert = LGFX_PANEL_INVERT;  // ILI9341: false (set in displayILI9341.h); ILI9488 and others: true (default below)
    _panel.config(cfg);
  }

#if TS_MODEL != TS_MODEL_UNDEFINED
  void configureTouch() {
    auto cfg = _touch.config();

#if TS_MODEL == TS_MODEL_XPT2046
    cfg.pin_sclk = 12;
    cfg.pin_mosi = 11;
    cfg.pin_miso = 13;
    cfg.pin_cs = TS_CS;
    cfg.bus_shared = true;
    applySpiHost(cfg);
    cfg.freq = LGFX_TOUCH_SPI_FREQ;
    cfg.offset_rotation = _rotationOffset;
#elif TS_MODEL == TS_MODEL_GT911 || TS_MODEL == TS_MODEL_FT6X36
    cfg.pin_sda = TS_SDA;
    cfg.pin_scl = TS_SCL;
    cfg.i2c_port = TS_I2C_PORT;
    cfg.i2c_addr = TS_I2C_ADDR;
    cfg.pin_int = (TS_INT == 255) ? -1 : TS_INT;
    cfg.pin_rst = (TS_RST == 255) ? -1 : TS_RST;
    cfg.x_min = 0;
    cfg.x_max = _panelWidth - 1;
    cfg.y_min = 0;
    cfg.y_max = _panelHeight - 1;
    cfg.offset_rotation = _rotationOffset;
    cfg.bus_shared = true;  // Wire is initialized in config.cpp on the same I2C port
#elif TS_MODEL == TS_MODEL_AXS15231B
    cfg.pin_sda = TS_SDA;
    cfg.pin_scl = TS_SCL;
    cfg.i2c_port = 1;
    cfg.i2c_addr = 0x3B;
    cfg.pin_int = TS_INT;
    cfg.pin_rst = TS_RST;
    cfg.x_min = 0;
    cfg.x_max = _panelWidth - 1;
    cfg.y_min = 0;
    cfg.y_max = _panelHeight - 1;
    cfg.offset_rotation = _rotationOffset;
    cfg.bus_shared = false;
#endif

    _touch.config(cfg);
    _panel.setTouch(&_touch);
  }
#endif

  public:
  LGFX_Base(int16_t panelWidth, int16_t panelHeight, uint8_t rotationOffset)
      : _panelWidth(panelWidth), _panelHeight(panelHeight), _rotationOffset(rotationOffset) {
    configureBus();
    configurePanel();
#if TS_MODEL != TS_MODEL_UNDEFINED
    configureTouch();
#endif
    setPanel(&_panel);
  }
};
