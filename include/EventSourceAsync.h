#pragma once

#include "EventSource.h"

namespace uvloop {

class EventSourceAsync : public EventSource {
public:
    using EventSource::EventSource;
    ~EventSourceAsync() override;

    // Thread-safe trigger.
    virtual void send() = 0;
};

} // namespace uvloop

