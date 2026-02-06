#pragma once

namespace uvloop {

// Similar to Qt / common event-loop bit flags.
enum IOEventFlag {
    IOEventFlagIn = 1 << 0,
    IOEventFlagOut = 1 << 1,
    IOEventFlagErr = 1 << 2,
    IOEventFlagHup = 1 << 3,
};

} // namespace uvloop

