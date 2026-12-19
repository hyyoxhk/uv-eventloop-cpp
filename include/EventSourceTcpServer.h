#pragma once

#include "EventSourceTcpConnection.h"

#include <cstdint>
#include <memory>
#include <string>

namespace uvloop {

using TcpConnectionCallback = std::function<void(std::shared_ptr<EventSourceTcpConnection>)>;

class EventSourceTcpServer : public EventSource {
public:
    using EventSource::EventSource;

    virtual bool listen(const std::string &address, std::uint16_t port, int backlog = 128) = 0;
    virtual void close() = 0;
    virtual std::uint16_t port() const noexcept = 0;
    virtual void setNewConnectionCallback(TcpConnectionCallback callback) = 0;
    virtual void setErrorCallback(TcpErrorCallback callback) = 0;
};

} // namespace uvloop
