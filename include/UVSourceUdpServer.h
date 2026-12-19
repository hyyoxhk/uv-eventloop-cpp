#pragma once

#include "EventSourceUdpServer.h"
#include "UVSourceUdpBase.h"

#include <utility>

namespace uvloop {

class UVSourceUdpServer final : public EventSourceUdpServer, private UVSourceUdpBase {
public:
    explicit UVSourceUdpServer(std::shared_ptr<UVLoop> loop)
        : EventSourceUdpServer(std::move(loop)) {}

    bool bind(const std::string &address, std::uint16_t port) override;
    std::uint16_t port() const noexcept override { return isEnabled() ? m_port : 0; }
    bool sendTo(const std::string &address, std::uint16_t port, const char *data,
                std::size_t size) override;
    void close() override;
    void setEnabled(bool enabled) override;
    void setDataCallback(UdpDatagramCallback callback) override {
        m_dataCallback = std::move(callback);
    }
    void setErrorCallback(UdpErrorCallback callback) override {
        m_errorCallback = std::move(callback);
    }

private:
    void onDatagram(const char *data, std::size_t size, const sockaddr *sender) override;

    UdpDatagramCallback m_dataCallback;
};

} // namespace uvloop
