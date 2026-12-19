#pragma once

#include "EventSource.h"

#include <cstddef>
#include <functional>

namespace uvloop {

using TcpDataCallback = std::function<void(const char *, std::size_t)>;
using TcpErrorCallback = std::function<void(int status)>;

class EventSourceTcpConnection : public EventSource {
public:
    using EventSource::EventSource;

    virtual bool write(const char *data, std::size_t size) = 0;
    virtual void close() = 0;
    virtual void setDataCallback(TcpDataCallback callback) = 0;
    virtual void setClosedCallback(EventCallback callback) = 0;
    virtual void setErrorCallback(TcpErrorCallback callback) = 0;
};

} // namespace uvloop
