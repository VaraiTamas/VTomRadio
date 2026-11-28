#pragma once

#include "../../core/options.h"
#if DSP_MODEL != DSP_DUMMY
#include "../display_select.h"
#include "widget.h"

class BtWidget : public Widget {
  public:
    BtWidget(yoDisplay* display, const BtWidgetConfig* cfg);
    ~BtWidget();
    void setConnected(bool connected);
    void invalidate();

  protected:
    void _draw() override;
    void _clear() override;
    void _reset() override;

  private:
    yoDisplay* _dsp;
    BtWidgetConfig _cfg;
    LGFX_Sprite* _spr = nullptr;
    bool _connected = false;
    bool _dirty = true;
};
#endif
