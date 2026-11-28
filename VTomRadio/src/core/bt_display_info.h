#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

inline void formatBtSampleRate(char* buffer, size_t size, uint32_t rate) {
    if (rate == 0) {
        snprintf(buffer, size, "---");
    } else if (rate < 1000) {
        snprintf(buffer, size, "%luHz", static_cast<unsigned long>(rate));
    } else {
        const unsigned long khz = rate / 1000;
        const unsigned long fraction = rate % 1000;
        if (fraction == 0) {
            snprintf(buffer, size, "%lukHz", khz);
        } else if (fraction % 100 == 0) {
            snprintf(buffer, size, "%lu.%lukHz", khz, fraction / 100);
        } else if (fraction % 10 == 0) {
            snprintf(buffer, size, "%lu.%02lukHz", khz, fraction / 10);
        } else {
            snprintf(buffer, size, "%lu.%03lukHz", khz, fraction);
        }
    }
}
