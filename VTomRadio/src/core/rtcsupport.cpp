#include "options.h"
#include "rtcsupport.h"

#if RTCSUPPORTED
    #include <Wire.h>
    #include <sys/time.h>
    #include <time.h>

RTC rtc;

bool RTC::init() {
    return begin(&Wire);
}

bool RTC::isRunning() {
    #if RTC_MODULE == DS3231
    return !lostPower();
    #endif
}

// A rendszeróra csak ennél későbbi érték esetén számít beállítottnak (2020-01-01).
static constexpr time_t MIN_VALID_EPOCH = 1577836800;

bool RTC::loadSystemClock() {
    if (!isRunning()) { return false; }
    if (time(nullptr) >= MIN_VALID_EPOCH) { return false; } // NTP was faster, keep its time
    const time_t utc = static_cast<time_t>(now().unixtime());
    if (utc < MIN_VALID_EPOCH) { return false; }
    const timeval tv = {utc, 0};
    return settimeofday(&tv, nullptr) == 0;
}

void RTC::storeEpoch(time_t utc) {
    adjust(DateTime(static_cast<uint32_t>(utc)));
}

#endif
