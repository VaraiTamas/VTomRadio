#include "../../core/options.h"
#if DSP_MODEL != DSP_DUMMY
#    include "../../core/config.h"
#    include "../display_select.h"
#    include "widgets.h"
#    include "../../core/fonts.h"
#    include "bitrate_layout.h"

BitrateWidget::~BitrateWidget() {
    if (_spr) {
        _spr->deleteSprite();
        delete _spr;
        _spr = nullptr;
    }
}

void BitrateWidget::init(BitrateBoxConfig boxconf, uint16_t fgcolor, uint16_t bgcolor) {
    Widget::init({boxconf.left, boxconf.top, 0, boxconf.align}, fgcolor, bgcolor);

    _box = boxconf;

    _bitrate = 0;
    _format = BF_UNKNOWN;

    memset(_buf, 0, sizeof(_buf));

    // sprite NULLÁZÁS BIZTOSRA
    if (_spr) {
        _spr->deleteSprite();
        delete _spr;
        _spr = nullptr;
    }
}

void BitrateWidget::_ensureSprite(uint16_t w, uint16_t h) {
    if (_spr && (_spr->width() == w) && (_spr->height() == h)) return; // ha van srite és mérete is jó, nem csinál semmit

    if (_spr) {
        _clear();
        _spr->deleteSprite();
    } else {
        _spr = new LGFX_Sprite(&dsp);
        _spr->setColorDepth(16);
        _spr->setPsram(true);
    }

    _spr->createSprite(w, h);
}

bool BitrateWidget::_applyFont() {
    _usingVlw = false;
    if (_box.textsize == 12 && font_vlw_12) {
        _spr->loadFont(font_vlw_12);
        _spr->setTextSize(1);
        _usingVlw = true;
    } else if (_box.textsize == 14 && font_vlw_14) {
        _spr->loadFont(font_vlw_14);
        _spr->setTextSize(1);
        _usingVlw = true;
    } else if (_box.textsize == 16 && font_vlw_16) {
        _spr->loadFont(font_vlw_16);
        _spr->setTextSize(1);
        _usingVlw = true;
    } else if (_box.textsize == 20 && font_vlw_20) {
        _spr->loadFont(font_vlw_20);
        _spr->setTextSize(1);
        _usingVlw = true;
    } else if (_box.textsize == 22 && font_vlw_22) {
        _spr->loadFont(font_vlw_22);
        _spr->setTextSize(1);
        _usingVlw = true;
    } else {
        _spr->unloadFont();
        _spr->setFont(nullptr);
        _spr->setTextSize(2);
    }

    return _usingVlw;
}

void BitrateWidget::setInfo(BitrateFormat format, uint16_t bitrate) {
    if (bitrate > 20000) { bitrate /= 1000; }
    if (!_bluetooth && format == _format && bitrate == _bitrate) return; // nincs változás, nincs újrarajzolás

    _bluetooth = false;
    _format = format;
    _bitrate = bitrate;
    _draw();
}

void BitrateWidget::setBluetoothInfo(const char* codec) {
    if (codec && !strcmp(codec, "aptX Adaptive")) codec = "aptX-AD";
    char newCodec[sizeof(_btCodec)];
    snprintf(newCodec, sizeof(newCodec), "%s",
             codec && codec[0] && strcmp(codec, "unknown") ? codec : "---");
    if (_bluetooth && !strcmp(newCodec, _btCodec)) return;

    _bluetooth = true;
    memcpy(_btCodec, newCodec, sizeof(_btCodec));
    _draw();
}

void BitrateWidget::_draw() {
    if (!_active) return;

    // Theme can change at runtime from the web editor. Keep widget colors in sync.
    _fgcolor = config.theme.bitrate;
    _bgcolor = config.theme.background;

    // A sprite a teljes területet felülírja; törlés csak méret/forma váltásnál kell (_ensureSprite).
    const BitrateLayout layout = bitrateLayout(_box.dimension, config.store.nameday, _bluetooth);
    _ensureSprite(layout.width, layout.height);
    if (!_bluetooth) _applyFont();

    _spr->fillSprite(_bgcolor);

    int w = _spr->width();
    int h = _spr->height();

    // =====================
    // KERET + HÁTTÉR
    // =====================

    if (_box.fill) {
        if (_box.radius > 0) {
            _spr->fillRoundRect(0, 0, w, h, _box.radius, _bgcolor);
        } else {
            _spr->fillRect(0, 0, w, h, _bgcolor);
        }
    }

    if (_box.border > 0) {
        for (uint8_t i = 0; i < _box.border; i++) {
            if (_box.radius > 0) {
                _spr->drawRoundRect(i, i, w - i * 2, h - i * 2, _box.radius, _fgcolor);
            } else {
                _spr->drawRect(i, i, w - i * 2, h - i * 2, _fgcolor);
            }
        }
    }

    // =====================
    // BITRATE STRING
    // =====================

    if (_bitrate == 0) {
        snprintf(_buf, sizeof(_buf), "---");
    } else if (_bitrate > 0 && _bitrate < 999) {
        snprintf(_buf, sizeof(_buf), "%d", _bitrate);
    } else {
        float br = (float)_bitrate / 1000;
        snprintf(_buf, sizeof(_buf), "%.1f", br);
    }

    const char* fmt = "";
    switch (_format) {
        case BF_MP3: fmt = "MP3"; break;
        case BF_AAC: fmt = "AAC"; break;
        case BF_FLAC: fmt = "FLAC"; break;
        case BF_OGG: fmt = "OGG"; break;
        case BF_WAV: fmt = "WAV"; break;
        case BF_VOR: fmt = "VOR"; break;
        case BF_OPU: fmt = "OPU"; break;
        default: fmt = "---"; break;
    }
    if (_bluetooth) fmt = _btCodec;

    _spr->setTextDatum(middle_center);
    const auto fitText = [this](const char* text, int maxWidth, int maxHeight) {
        const float baseSize = _usingVlw ? 1.0f : 2.0f;
        _spr->setTextSize(baseSize);
        const int textWidth = _spr->textWidth(text);
        const int textHeight = _spr->fontHeight();
        float scale = 1.0f;
        if (textWidth > maxWidth && maxWidth > 0)
            scale = static_cast<float>(maxWidth) / textWidth;
        if (textHeight > maxHeight && maxHeight > 0) {
            const float heightScale = static_cast<float>(maxHeight) / textHeight;
            if (heightScale < scale) scale = heightScale;
        }
        _spr->setTextSize(baseSize * scale);
    };

    if (_bluetooth) {
        const auto bounds = bluetoothBadgeLayout(w, h, 0);
        NamedayWidgetConfig namedayConfig;
        memcpy_P(&namedayConfig, &namedayConf, sizeof(namedayConfig));
        const struct {
            uint16_t size;
            const uint8_t* font;
        } fonts[] = {
            {20, font_vlw_20}, {18, font_vlw_18}, {16, font_vlw_16},
            {14, font_vlw_14}, {12, font_vlw_12}, {9, font_vlw_9}, {8, font_vlw_8}
        };
        bool fontFits = false;
        for (const auto& font : fonts) {
            if (font.size > namedayConfig.textsize1 || !font.font || !_spr->loadFont(font.font)) continue;
            _spr->setTextSize(1);
            if (_spr->textWidth(fmt) <= bounds.textMaxWidth && _spr->fontHeight() <= h - 2) {
                fontFits = true;
                break;
            }
        }
        if (!fontFits) {
            _spr->unloadFont();
            _spr->setFont(nullptr);
            _spr->setTextSize(1);
        }
        const int textWidth = _spr->textWidth(fmt);
        const auto badge = bluetoothBadgeLayout(w, h, textWidth < bounds.textMaxWidth ? textWidth : bounds.textMaxWidth);
        const int iconBottom = badge.iconTop + badge.iconHeight - 1;
        const int quarter = (badge.iconHeight - 1) / 4;
        _spr->drawLine(badge.iconX, badge.iconTop, badge.iconX, iconBottom, _fgcolor);
        _spr->drawLine(badge.iconX, badge.iconTop, badge.iconX + badge.iconHalfWidth, badge.iconTop + quarter, _fgcolor);
        _spr->drawLine(badge.iconX + badge.iconHalfWidth, badge.iconTop + quarter,
                       badge.iconX - badge.iconHalfWidth, iconBottom - quarter, _fgcolor);
        _spr->drawLine(badge.iconX - badge.iconHalfWidth, badge.iconTop + quarter,
                       badge.iconX + badge.iconHalfWidth, iconBottom - quarter, _fgcolor);
        _spr->drawLine(badge.iconX + badge.iconHalfWidth, iconBottom - quarter, badge.iconX, iconBottom, _fgcolor);
        _spr->setTextDatum(middle_left);
        _spr->setTextColor(_fgcolor, _bgcolor);
        _spr->setClipRect(badge.textX, 1, w - badge.textX - 1, h - 2);
        _spr->drawString(fmt, badge.textX, h / 2);
        _spr->clearClipRect();
        _spr->pushSprite(_config.left, _config.top);
        return;
    }

    /****** ELRENDEZÉS ******/
    _spr->setTextColor(_fgcolor, _bgcolor);
    fitText(_buf, layout.fieldWidth - 4, layout.fieldHeight);
    _spr->drawString(_buf, layout.valueX, layout.valueY);
    if (layout.horizontal) {
        const int halfW = w / 2;
        if (_box.radius > 0) {
            _spr->fillRoundRect(halfW, 0, w - halfW, h, _box.radius, _fgcolor);
            _spr->fillRect(halfW, 0, _box.radius, h, _fgcolor);
        } else {
            _spr->fillRect(halfW, _box.border, w - halfW - _box.border,
                           h - _box.border * 2, _fgcolor);
        }
    } else {
        const int halfH = h / 2;
        if (_box.radius > 0) {
            _spr->fillRoundRect(0, halfH, w, h - halfH, _box.radius, _fgcolor);
            _spr->fillRect(0, halfH, w, _box.radius, _fgcolor);
        } else {
            _spr->fillRect(0, halfH, w, h - halfH, _fgcolor);
        }
    }
    _spr->setTextColor(_bgcolor, _fgcolor);
    fitText(fmt, layout.fieldWidth - 4, layout.fieldHeight);
    _spr->drawString(fmt, layout.formatX, layout.formatY);
    _spr->pushSprite(_config.left, _config.top);
    /*
    //#if // OLED DISPLAY
    // Serial.printf(
    // "widget.cpp--> BITRATE-- left: %d, top: %d, dimension: %d _bitrate: %d, textsize: %d \n ", _config.left, _config.top, _box.dimension, _bitrate, _config.textsize
    // );
    // felső: üres keret (bitrate szám)
    dsp.drawRect(_config.left, _config.top, _box.dimension, _box.dimension, GRAY_5);
    // alsó: kitöltött (formátum)
    dsp.fillRect(_config.left, _config.top + _box.dimension / 2, _box.dimension, _box.dimension / 2, GRAY_5);
    // -------- bitrate szám --------
    dsp.setFont(nullptr);
    dsp.setTextSize(_config.textsize);
    dsp.setTextColor(GRAY_2);

    if (_bitrate < 999) {
        snprintf(_buf, 6, "%d", _bitrate); // Módisítás "bitrate"
    } else {
        float _br = (float)_bitrate / 1000;
        snprintf(_buf, 6, "%.1f", _br);
    }
    uint8_t cw = CHARWIDTH * _config.textsize;
    uint8_t ch = CHARHEIGHT * _config.textsize;
    dsp.setCursor((_config.left + (_box.dimension - strlen(_buf) * cw) / 2) + 1, _config.top + (_box.dimension / 4) - ch / 2 + 1);
    dsp.print(_buf);
    // -------- formátum szöveg --------
    dsp.setTextColor(BLACK);
    const char* fmt = "";
    switch (_format) {
        case BF_MP3: fmt = "MP3"; break;
        case BF_AAC: fmt = "AAC"; break;
        case BF_FLAC: fmt = "FLC"; break;
        case BF_OGG: fmt = "OGG"; break;
        case BF_WAV: fmt = "WAV"; break;
        case BF_VOR: fmt = "VOR"; break;
        case BF_OPU: fmt = "OPU"; break;
        default: return;
    }
    dsp.setCursor((_config.left + (_box.dimension - strlen(fmt) * cw) / 2) + 1, _config.top + (3 * _box.dimension / 4) - ch / 2);
    dsp.print(fmt);
    //#endif
    */
}

void BitrateWidget::_clear() {
    if (_spr) {
        dsp.fillRect(_config.left, _config.top, _spr->width(), _spr->height(), config.theme.background);
    }
}

void BitrateWidget::refresh() {
    _draw();
}

#endif // DSP_MODEL != DSP_DUMMY
