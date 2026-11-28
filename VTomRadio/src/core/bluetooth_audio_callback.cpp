#include "options.h"

#ifdef USE_BLUETOOTH
#include "bluetooth.h"
#include <string.h>

void audio_process_i2s(int32_t* samples, int16_t frames, bool* continueI2S) {
    (void)continueI2S;
    if (!samples || frames <= 0) return;
    bluetooth.pushSourcePcm(samples, static_cast<size_t>(frames));
    if (bluetooth.silenceLocalDacForSource()) {
        memset(samples, 0, static_cast<size_t>(frames) * 2U * sizeof(int32_t));
    }
}
#endif
