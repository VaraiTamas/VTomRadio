// (MB) Low audio buffer indicator: a white square with a black "!".
// Position: BUFWARN_LEFT, BUFWARN_TOP, BUFWARN_SIZE (in the display conf file).
#pragma once

#include "../../core/options.h"
#if DSP_MODEL != DSP_DUMMY
#    include "../display_select.h"
#    include "widget.h"

class BufWarnWidget : public Widget {
  public:
    BufWarnWidget(yoDisplay* display, uint16_t left, uint16_t top, uint16_t size);
    void setShown(bool on);
    bool shown() const { return _shown; }

  protected:
    void _draw() override;
    void _clear() override;

  private:
    yoDisplay* _dsp;
    uint16_t   _size;
    bool       _shown = false;
};
#endif
