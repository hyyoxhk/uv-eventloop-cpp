#pragma once

#include <cstdint>

#include "uvloop/eventsource.h"

namespace uvloop {

class EventSourceTime : public EventSource {
public:
    using EventSource::EventSource;
    ~EventSourceTime() override;

    // First fire timeout in milliseconds.
    virtual uint64_t timeoutMs() const = 0;
    virtual void setTimeoutMs(uint64_t timeoutMs) = 0;

    // Repeat interval in milliseconds. 0 means oneshot.
    virtual uint64_t repeatMs() const = 0;
    virtual void setRepeatMs(uint64_t repeatMs) = 0;
};

} // namespace uvloop

