// (MB) Low audio buffer indicator: a white square with a black "!".
#include "../../core/options.h"
#if DSP_MODEL != DSP_DUMMY
#    include "bufWarnWidget.h"
#    include "../../core/config.h"

BufWarnWidget::BufWarnWidget(yoDisplay* display, uint16_t left, uint16_t top, uint16_t size) : _dsp(display), _size(size) {
    Widget::init({left, top, 0, WA_LEFT}, TFT_BLACK, config.theme.background);
    _width = _backMove.width = size;
}

void BufWarnWidget::setShown(bool on) {
    if (_shown == on) return;
    _shown = on;
    if (_active && !_locked) _draw();
}

void BufWarnWidget::_clear() {
    _dsp->fillRect(_config.left, _config.top, _size, _size, config.theme.background);
}

void BufWarnWidget::_draw() {
    if (!_active || _locked) return;
    if (!_shown) {
        _clear();
        return;
    }
    const int32_t x = _config.left, y = _config.top, s = _size;
    _dsp->fillRect(x, y, s, s, TFT_WHITE);
    const int32_t ew = max<int32_t>(2, s / 6);  // width of the "!" (3 px for size 18)
    const int32_t ex = x + (s - ew) / 2;
    const int32_t pad = s / 6;                  // top/bottom margin (3 px for size 18)
    const int32_t dotTop = y + s - pad - ew;
    _dsp->fillRect(ex, y + pad, ew, dotTop - (ew - 1) - (y + pad), TFT_BLACK);  // bar
    _dsp->fillRect(ex, dotTop, ew, ew, TFT_BLACK);                              // dot
}
#endif
