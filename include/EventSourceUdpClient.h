#pragma once

#include "EventSource.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace uvloop {

using UdpDataCallback = std::function<void(const char *data, std::size_t size)>;

class EventSourceUdpClient : public EventSource {
public:
    using EventSource::EventSource;

    // Select a default peer. UDP does not perform a handshake.
    virtual bool connect(const std::string &address, std::uint16_t port) = 0;
    virtual bool send(const char *data, std::size_t size) = 0;
    virtual void close() = 0;
    virtual void setDataCallback(UdpDataCallback callback) = 0;
    virtual void setErrorCallback(UdpErrorCallback callback) = 0;
};

} // namespace uvloop
