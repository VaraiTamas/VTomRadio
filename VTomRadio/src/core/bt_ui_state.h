#pragma once

constexpr bool btInputControlPending(bool commandBusy, bool backgroundRssiPoll,
                                     bool refreshPending) {
    return refreshPending || (commandBusy && !backgroundRssiPoll);
}
