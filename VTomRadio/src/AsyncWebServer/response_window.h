#pragma once

#include <stddef.h>

namespace async_web {
constexpr size_t responseSendSpace(size_t available, size_t mss, size_t written, size_t acknowledged) {
    const size_t outstanding = written > acknowledged ? written - acknowledged : 0;
    const size_t window = 2 * mss;
    if (outstanding >= window) return 0;
    const size_t remaining = window - outstanding;
    const size_t packet = available < mss ? available : mss;
    return packet < remaining ? packet : remaining;
}
}
