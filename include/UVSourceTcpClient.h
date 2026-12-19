#pragma once

#include "EventSourceTcpClient.h"

#include <utility>
#include <uv.h>

namespace uvloop {

class UVSourceTcpConnection;

class UVSourceTcpClient final : public EventSourceTcpClient {
public:
    explicit UVSourceTcpClient(std::shared_ptr<UVLoop> loop)
        : EventSourceTcpClient(std::move(loop)) {}
    ~UVSourceTcpClient() override { close(); }

    bool connect(const std::string &address, std::uint16_t port) override;
    void close() override;
    void setEnabled(bool enabled) override;
    std::shared_ptr<EventSourceTcpConnection> connection() const override;
    void setConnectedCallback(EventCallback callback) override {
        m_connectedCallback = std::move(callback);
    }
    void setErrorCallback(TcpErrorCallback callback) override {
        m_errorCallback = std::move(callback);
    }

private:
    friend class UVSourceTcpConnection;
    static void connectCb(uv_connect_t *request, int status);

    std::shared_ptr<UVSourceTcpConnection> m_connection;
    std::string m_address;
    std::uint16_t m_port = 0;
    EventCallback m_connectedCallback;
    TcpErrorCallback m_errorCallback;
};

} // namespace uvloop
