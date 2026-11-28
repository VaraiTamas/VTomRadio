#include "../../core/options.h"
#if DSP_MODEL != DSP_DUMMY
#include "btWidget.h"
#include "../../core/config.h"

BtWidget::BtWidget(yoDisplay* display, const BtWidgetConfig* cfg) : _dsp(display) {
    memcpy_P(&_cfg, cfg, sizeof(_cfg));
    Widget::init({_cfg.left, _cfg.top, 0, WA_RIGHT}, config.theme.bt_widget_inactive, config.theme.bt_widget_bg);
    _width = _backMove.width = _cfg.width;
    _spr = new LGFX_Sprite(_dsp);
    if (_spr) {
        _spr->setColorDepth(16);
        _spr->setPsram(true);
        if (_spr->createSprite(_cfg.width, _cfg.height)) return;
        delete _spr;
        _spr = nullptr;
    }
    Serial.println("[BT-WIDGET] Unable to allocate icon sprite");
}

BtWidget::~BtWidget() {
    if (_spr) {
        _spr->deleteSprite();
        delete _spr;
    }
}

void BtWidget::setConnected(bool connected) {
    if (_connected == connected) return;
    _connected = connected;
    invalidate();
}

void BtWidget::invalidate() {
    _dirty = true;
    if (_active && !_locked) _draw();
}

void BtWidget::_reset() {
    _dirty = true;
}

void BtWidget::_clear() {
    _dsp->fillRect(_config.left, _config.top, _cfg.width, _cfg.height, config.theme.bt_widget_bg);
}

void BtWidget::_draw() {
    if (!_active || _locked || !_spr) return;
    if (_dirty) {
        _spr->fillSprite(config.theme.bt_widget_bg);
        const uint16_t color = _connected ? config.theme.bt_widget_active : config.theme.bt_widget_inactive;
        const int center = _cfg.width / 2;
        const int top = 3;
        const int bottom = _cfg.height - 4;
        const int height = bottom - top;
        const int halfWidth = height / 3;
        const int upper = top + height / 4;
        const int lower = bottom - height / 4;
        const float radius = _cfg.height / 25.0f;
        _spr->drawWideLine(center, top, center, bottom, radius, color);
        _spr->drawWideLine(center, top, center + halfWidth, upper, radius, color);
        _spr->drawWideLine(center + halfWidth, upper, center - halfWidth, lower, radius, color);
        _spr->drawWideLine(center - halfWidth, upper, center + halfWidth, lower, radius, color);
        _spr->drawWideLine(center + halfWidth, lower, center, bottom, radius, color);
        _dirty = false;
    }
    _spr->pushSprite(_config.left, _config.top);
}
#endif
