#pragma once

#include "EventSourceTcpConnection.h"
#include "UVSourceBase.h"

#include <utility>

namespace uvloop {

class UVSourceTcpClient;

class UVSourceTcpConnection final : public EventSourceTcpConnection, private UVSourceBase {
public:
    explicit UVSourceTcpConnection(std::shared_ptr<UVLoop> loop)
        : EventSourceTcpConnection(std::move(loop)) {}

    bool write(const char *data, std::size_t size) override;
    void close() override;
    void setEnabled(bool enabled) override;
    void setDataCallback(TcpDataCallback callback) override {
        m_dataCallback = std::move(callback);
    }
    void setClosedCallback(EventCallback callback) override {
        m_closedCallback = std::move(callback);
    }
    void setErrorCallback(TcpErrorCallback callback) override {
        m_errorCallback = std::move(callback);
    }

private:
    friend class UVSourceTcpClient;
    friend class UVSourceTcpServer;

    uv_stream_t *stream() const { return reinterpret_cast<uv_stream_t *>(m_handle); }
    int startReading();
    static void readCb(uv_stream_t *stream, ssize_t size, const uv_buf_t *buffer);
    void closeWithError(int status);

    std::weak_ptr<UVSourceTcpClient> m_client;
    TcpDataCallback m_dataCallback;
    EventCallback m_closedCallback;
    TcpErrorCallback m_errorCallback;
};

} // namespace uvloop
