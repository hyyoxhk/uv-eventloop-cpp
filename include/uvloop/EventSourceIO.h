#pragma once

#include "uvloop/EventSource.h"

namespace uvloop {

class EventSourceIO : public EventSource {
public:
    using EventSource::EventSource;
    ~EventSourceIO() override;

    virtual int fd() const = 0;
    virtual void setFd(int fd) = 0;

    // Bitmask, see `IOEventFlag.h`.
    virtual int events() const = 0;
    virtual void setEvents(int flags) = 0;

    // Bitmask, see `IOEventFlag.h`.
    virtual int revents() const = 0;
};

} // namespace uvloop

