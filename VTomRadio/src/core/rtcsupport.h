#pragma once

#define RTCSUPPORTED (RTC_SDA != 255 && RTC_SCL != 255 && (RTC_MODULE == DS3231))

#if RTCSUPPORTED
    #include "RTClib.h"

    #if RTC_MODULE == DS3231
class RTC : public RTC_DS3231 {
    #else
        #error ONLY DS3231 MODULE SUPPORTED
    #endif
  public:
    bool init();
    bool isRunning();
    // The RTC keeps UTC; the local time (with daylight saving) comes from the TZ rule of the system clock.
    bool loadSystemClock();
    void storeEpoch(time_t utc);
};
extern RTC rtc;
#endif
