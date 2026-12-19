#pragma once

#include "EventSource.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace uvloop {

using UdpDatagramCallback = std::function<void(const char *data, std::size_t size,
                                               const std::string &address, std::uint16_t port)>;

class EventSourceUdpServer : public EventSource {
public:
    using EventSource::EventSource;

    virtual bool bind(const std::string &address, std::uint16_t port) = 0;
    virtual std::uint16_t port() const noexcept = 0;
    virtual bool sendTo(const std::string &address, std::uint16_t port, const char *data,
                        std::size_t size) = 0;
    virtual void close() = 0;
    virtual void setDataCallback(UdpDatagramCallback callback) = 0;
    virtual void setErrorCallback(UdpErrorCallback callback) = 0;
};

} // namespace uvloop
