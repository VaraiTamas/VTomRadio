#include "../src/core/bt_ui_state.h"

static_assert(!btInputControlPending(false, false, false));
static_assert(!btInputControlPending(true, true, false),
              "Periodic RSSI polling must not disable the refresh button");
static_assert(btInputControlPending(true, false, false),
              "A foreground command must remain visible as busy");
static_assert(btInputControlPending(true, true, true),
              "A refresh queued during RSSI polling must remain pending");
static_assert(btInputControlPending(false, false, true),
              "A queued refresh must stay pending until it starts");
