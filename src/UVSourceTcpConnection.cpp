#include "UVSourceTcpConnection.h"

#include "UVSourceTcpClient.h"

#include <cstdlib>
#include <cstring>
#include <limits>

namespace uvloop {

int UVSourceTcpConnection::startReading() {
    m_handle->data = this;
    auto allocate = [](uv_handle_t *, std::size_t size, uv_buf_t *buffer) {
        buffer->base = static_cast<char *>(std::malloc(size));
        buffer->len = buffer->base ? size : 0;
    };
    const int status = uv_read_start(stream(), allocate, readCb);
    m_enabled = status == 0;
    return status;
}

void UVSourceTcpConnection::readCb(uv_stream_t *stream, ssize_t size, const uv_buf_t *buffer) {
    std::unique_ptr<char, decltype(&std::free)> data(buffer->base, std::free);
    auto *self = static_cast<UVSourceTcpConnection *>(stream->data);
    if (!self || size == 0 || uv_is_closing(reinterpret_cast<uv_handle_t *>(stream))) {
        return;
    }
    auto keepAlive = self->shared_from_this();
    if (size == UV_EOF) {
        self->close();
    } else if (size < 0) {
        self->closeWithError(static_cast<int>(size));
    } else if (self->m_dataCallback) {
        self->m_dataCallback(data.get(), static_cast<std::size_t>(size));
    }
}

bool UVSourceTcpConnection::write(const char *data, std::size_t size) {
    if (!isEnabled() || (!data && size) || size > std::numeric_limits<unsigned int>::max() ||
        size > std::numeric_limits<std::size_t>::max() - sizeof(uv_write_t)) {
        return false;
    }
    // Keep the copied bytes immediately after the request until libuv completes the write.
    auto *request = static_cast<uv_write_t *>(std::malloc(sizeof(uv_write_t) + size));
    if (!request) {
        return false;
    }
    auto buffer =
        uv_buf_init(reinterpret_cast<char *>(request + 1), static_cast<unsigned int>(size));
    if (size) {
        std::memcpy(buffer.base, data, size);
    }
    const int status = uv_write(request, stream(), &buffer, 1, [](uv_write_t *req, int result) {
        auto *handle = reinterpret_cast<uv_handle_t *>(req->handle);
        std::free(req);
        if (result < 0 && !uv_is_closing(handle)) {
            static_cast<UVSourceTcpConnection *>(handle->data)->closeWithError(result);
        }
    });
    if (status < 0) {
        std::free(request);
        if (auto callback = m_errorCallback) {
            callback(status);
        }
        return false;
    }
    return true;
}

void UVSourceTcpConnection::closeWithError(int status) {
    auto keepAlive = shared_from_this();
    close();
    if (m_errorCallback) {
        m_errorCallback(status);
    }
}

void UVSourceTcpConnection::close() {
    if (!m_handle) {
        return;
    }
    auto keepAlive = shared_from_this();
    m_enabled = false;
    if (auto client = m_client.lock()) {
        client->m_enabled = false;
        client->m_connection.reset();
    }
    if (!m_closedCallback) {
        cleanup();
        return;
    }

    // Only the notification outlives the connection. Never retain the loop while closing.
    struct CloseNotification {
        std::weak_ptr<UVLoop> loop;
        EventCallback callback;
    };
    m_handle->data = new CloseNotification{m_loop, std::move(m_closedCallback)};
    uv_close(std::exchange(m_handle, nullptr), [](uv_handle_t *handle) {
        std::unique_ptr<CloseNotification> notification(
            static_cast<CloseNotification *>(handle->data));
        std::free(handle);
        if (!notification->loop.expired()) {
            notification->callback();
        }
    });
}

void UVSourceTcpConnection::setEnabled(bool enabled) {
    if (!enabled) {
        close();
    }
}

} // namespace uvloop
