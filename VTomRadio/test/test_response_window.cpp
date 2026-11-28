#include "../src/AsyncWebServer/response_window.h"
#include <initializer_list>

using async_web::responseSendSpace;

static_assert(responseSendSpace(5744, 1460, 0, 0) == 1460, "A new response sends at most one segment");
static_assert(responseSendSpace(5744, 1460, 1460, 0) == 1460, "At most two segments may be in flight");
static_assert(responseSendSpace(5744, 1460, 2920, 0) == 0, "Polling must not keep filling an unacknowledged queue");
static_assert(responseSendSpace(5744, 1460, 2920, 100) == 100, "A partial acknowledgement only releases that much space");
static_assert(responseSendSpace(5744, 1460, 2920, 1460) == 1460, "An acknowledged segment allows the next segment");
static_assert(responseSendSpace(200, 1460, 0, 0) == 200, "Respect a small TCP window");
static_assert(responseSendSpace(5744, 536, 0, 0) == 536, "Respect the negotiated segment size");
static_assert(responseSendSpace(5744, 0, 0, 0) == 0, "A disconnected client cannot send");

constexpr bool boundedOutstandingData() {
    for (size_t mss : {size_t(536), size_t(1460)}) {
        for (size_t outstanding = 0; outstanding <= 4 * mss; ++outstanding) {
            const size_t space = responseSendSpace(5744, mss, outstanding + 100, 100);
            if (space > mss) return false;
            if (outstanding >= 2 * mss ? space != 0 : outstanding + space > 2 * mss) return false;
        }
    }
    return true;
}

static_assert(boundedOutstandingData(), "Partial ACKs and repeated polls must preserve the two-segment bound");
