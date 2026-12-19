#include "UVSourceTcpServer.h"

#include "TcpUtils.h"
#include "UVLoop.h"
#include "UVSourceTcpConnection.h"

namespace uvloop {

bool UVSourceTcpServer::listen(const std::string &address, std::uint16_t port, int backlog) {
    close();
    sockaddr_storage storage{};
    auto *addr = reinterpret_cast<sockaddr *>(&storage);
    int status = backlog > 0 ? detail::parseAddress(address, port, storage) : UV_EINVAL;
    if (status == 0) {
        status = detail::initTcp(m_loop->nativeHandle(), m_handle, this);
    }
    auto *tcp = reinterpret_cast<uv_tcp_t *>(m_handle);
    if (status == 0) {
        status = uv_tcp_bind(tcp, addr, 0);
    }
    if (status == 0) {
        status = uv_listen(reinterpret_cast<uv_stream_t *>(tcp), backlog, connectionCb);
    }
    if (status == 0 && port == 0) {
        int length = sizeof(storage);
        status = uv_tcp_getsockname(tcp, addr, &length);
        port = storage.ss_family == AF_INET
                   ? ntohs(reinterpret_cast<sockaddr_in *>(&storage)->sin_port)
                   : ntohs(reinterpret_cast<sockaddr_in6 *>(&storage)->sin6_port);
    }
    if (status < 0) {
        cleanup();
        if (auto callback = m_errorCallback) {
            callback(status);
        }
        return false;
    }
    m_address = address;
    m_port = port;
    m_backlog = backlog;
    m_enabled = true;
    return true;
}

void UVSourceTcpServer::close() {
    m_enabled = false;
    cleanup();
}

void UVSourceTcpServer::setEnabled(bool enabled) {
    if (!enabled) {
        close();
    } else if (!isEnabled() && !m_address.empty()) {
        listen(m_address, m_port, m_backlog);
    }
}

void UVSourceTcpServer::connectionCb(uv_stream_t *server, int status) {
    auto *self = static_cast<UVSourceTcpServer *>(server->data);
    if (!self) {
        return;
    }
    auto keepAlive = self->shared_from_this();
    auto peer = std::make_shared<UVSourceTcpConnection>(self->m_loop);
    if (status == 0) {
        status = detail::initTcp(server->loop, peer->m_handle, peer.get());
    }
    if (status == 0) {
        status = uv_accept(server, peer->stream());
    }
    if (status == 0) {
        status = peer->startReading();
    }
    if (status < 0) {
        if (self->m_errorCallback) {
            self->m_errorCallback(status);
        }
    } else if (self->m_newConnectionCallback) {
        self->m_newConnectionCallback(peer);
    }
}

} // namespace uvloop
