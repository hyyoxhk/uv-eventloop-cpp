#include "UVSourceTcpClient.h"

#include "SocketUtils.h"
#include "UVLoop.h"
#include "UVSourceTcpConnection.h"

#include <new>

namespace uvloop {

bool UVSourceTcpClient::connect(const std::string &address, std::uint16_t port) {
    close();
    sockaddr_storage storage{};
    int status = port ? detail::parseAddress(address, port, storage) : UV_EINVAL;
    auto peer = std::make_shared<UVSourceTcpConnection>(m_loop);
    if (status == 0) {
        // Closing the pending handle clears data and cancels only this attempt.
        status = detail::initTcp(m_loop->nativeHandle(), peer->m_handle, this);
    }
    if (status == 0) {
        auto *request = new (std::nothrow) uv_connect_t{};
        auto *tcp = reinterpret_cast<uv_tcp_t *>(peer->m_handle);
        status = request ? uv_tcp_connect(request, tcp, reinterpret_cast<sockaddr *>(&storage),
                                          connectCb)
                         : UV_ENOMEM;
        if (status < 0) {
            delete request;
        }
    }
    if (status < 0) {
        if (auto callback = m_errorCallback) {
            callback(status);
        }
        return false;
    }
    m_address = address;
    m_port = port;
    m_connection = std::move(peer);
    m_enabled = true;
    return true;
}

void UVSourceTcpClient::connectCb(uv_connect_t *request, int status) {
    auto *client = static_cast<UVSourceTcpClient *>(request->handle->data);
    delete request;
    if (!client) {
        return;
    }
    auto self = std::static_pointer_cast<UVSourceTcpClient>(client->shared_from_this());
    if (status == 0) {
        status = self->m_connection->startReading();
    }
    if (status < 0) {
        // A retry from the error callback must see no previous connection.
        self->close();
        if (self->m_errorCallback) {
            self->m_errorCallback(status);
        }
        return;
    }
    self->m_connection->m_client = self;
    if (self->m_connectedCallback) {
        self->m_connectedCallback();
    }
}

std::shared_ptr<EventSourceTcpConnection> UVSourceTcpClient::connection() const {
    return m_connection && m_connection->isEnabled() ? m_connection : nullptr;
}

void UVSourceTcpClient::close() {
    m_enabled = false;
    if (auto peer = std::move(m_connection)) {
        peer->close();
    }
}

void UVSourceTcpClient::setEnabled(bool enabled) {
    if (!enabled) {
        close();
    } else if (!isEnabled() && !m_address.empty()) {
        connect(m_address, m_port);
    }
}

} // namespace uvloop
