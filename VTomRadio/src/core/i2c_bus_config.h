#pragma once

#define I2C_TOUCH_ENABLED (TS_MODEL == TS_MODEL_FT6X36 || TS_MODEL == TS_MODEL_GT911 || TS_MODEL == TS_MODEL_AXS15231B)

#if RTCSUPPORTED && I2C_TOUCH_ENABLED && (RTC_SDA != TS_SDA || RTC_SCL != TS_SCL)
#error "RTC and I2C touch share Wire: set RTC_SDA/RTC_SCL and TS_SDA/TS_SCL to the same physical bus pins in myoptions.h"
#endif

#if RTCSUPPORTED
#define SHARED_I2C_SDA RTC_SDA
#define SHARED_I2C_SCL RTC_SCL
#elif I2C_TOUCH_ENABLED
#define SHARED_I2C_SDA TS_SDA
#define SHARED_I2C_SCL TS_SCL
#endif
