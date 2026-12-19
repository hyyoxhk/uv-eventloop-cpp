#pragma once

#include "EventSourceTcpConnection.h"

#include <cstdint>
#include <memory>
#include <string>

namespace uvloop {

class EventSourceTcpClient : public EventSource {
public:
    using EventSource::EventSource;

    virtual bool connect(const std::string &address, std::uint16_t port) = 0;
    virtual void close() = 0;
    virtual std::shared_ptr<EventSourceTcpConnection> connection() const = 0;
    virtual void setConnectedCallback(EventCallback callback) = 0;
    virtual void setErrorCallback(TcpErrorCallback callback) = 0;
};

} // namespace uvloop
