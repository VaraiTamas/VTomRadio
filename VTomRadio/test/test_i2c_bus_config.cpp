#define TS_MODEL_FT6X36 3
#define TS_MODEL_GT911 2
#define TS_MODEL_AXS15231B 4

#ifndef TS_MODEL
#define TS_MODEL 1
#define RTCSUPPORTED 1
#define RTC_SDA 8
#define RTC_SCL 9
#define TS_SDA 8
#define TS_SCL 7
#define EXPECT_SDA 8
#define EXPECT_SCL 9
#endif

#include "../src/core/i2c_bus_config.h"

#if RTCSUPPORTED || I2C_TOUCH_ENABLED
static_assert(SHARED_I2C_SDA == EXPECT_SDA);
static_assert(SHARED_I2C_SCL == EXPECT_SCL);
#elif defined(SHARED_I2C_SDA) || defined(SHARED_I2C_SCL)
#error "I2C pins must not be selected when neither RTC nor I2C touch is enabled"
#endif
