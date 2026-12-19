#pragma once

#include "EventSourceTcpServer.h"
#include "UVSourceBase.h"

#include <utility>

namespace uvloop {

class UVSourceTcpServer final : public EventSourceTcpServer, private UVSourceBase {
public:
    explicit UVSourceTcpServer(std::shared_ptr<UVLoop> loop)
        : EventSourceTcpServer(std::move(loop)) {}

    bool listen(const std::string &address, std::uint16_t port, int backlog = 128) override;
    void close() override;
    void setEnabled(bool enabled) override;
    std::uint16_t port() const noexcept override { return isEnabled() ? m_port : 0; }
    void setNewConnectionCallback(TcpConnectionCallback callback) override {
        m_newConnectionCallback = std::move(callback);
    }
    void setErrorCallback(TcpErrorCallback callback) override {
        m_errorCallback = std::move(callback);
    }

private:
    static void connectionCb(uv_stream_t *server, int status);

    std::string m_address;
    std::uint16_t m_port = 0;
    int m_backlog = 128;
    TcpConnectionCallback m_newConnectionCallback;
    TcpErrorCallback m_errorCallback;
};

} // namespace uvloop
