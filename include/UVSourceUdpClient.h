#pragma once

#include "EventSourceUdpClient.h"
#include "UVSourceUdpBase.h"

#include <utility>

namespace uvloop {

class UVSourceUdpClient final : public EventSourceUdpClient, private UVSourceUdpBase {
public:
    explicit UVSourceUdpClient(std::shared_ptr<UVLoop> loop)
        : EventSourceUdpClient(std::move(loop)) {}

    bool connect(const std::string &address, std::uint16_t port) override;
    bool send(const char *data, std::size_t size) override;
    void close() override;
    void setEnabled(bool enabled) override;
    void setDataCallback(UdpDataCallback callback) override {
        m_dataCallback = std::move(callback);
    }
    void setErrorCallback(UdpErrorCallback callback) override {
        m_errorCallback = std::move(callback);
    }

private:
    void onDatagram(const char *data, std::size_t size, const sockaddr *sender) override;

    UdpDataCallback m_dataCallback;
};

} // namespace uvloop
