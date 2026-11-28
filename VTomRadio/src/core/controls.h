#ifndef controls_h
#define controls_h
#include "common.h"

boolean checklpdelay(int m, unsigned long &tstamp);

void initControls();
void loopControls();
#if (ENC_BTNL!=255 && ENC_BTNR!=255) || (ENC2_BTNL!=255 && ENC2_BTNR!=255)
class myEncoder;
void encodersLoop(myEncoder *enc, bool first=true);
#endif
void encoder1Loop();
void encoder2Loop();
void irLoop();
void irNumber(uint8_t num);
void irBlink();
void controlsEvent(bool toRight, int8_t volDelta = 0);

void onBtnClick(int id);
void onBtnDoubleClick(int id);
void onBtnDuringLongPress(int id);
void onBtnLongPressStart(int id);
void onBtnLongPressStop(int id);

void setIRTolerance(uint8_t tl);
void flipTS();
void irWakeup();
bool isIrPowerCode(uint32_t code) ;
void irBackspace();
extern __attribute__((weak)) void ctrls_on_loop();

#endif
