#include "UVSourceUdpServer.h"

#include "SocketUtils.h"
#include "UVLoop.h"

namespace uvloop {

bool UVSourceUdpServer::bind(const std::string &address, std::uint16_t port) {
    close();
    const int status = open(m_loop->nativeHandle(), address, port, Mode::Bind);
    if (status < 0) {
        return reportError(status);
    }
    m_enabled = true;
    return true;
}

bool UVSourceUdpServer::sendTo(const std::string &address, std::uint16_t port, const char *data,
                               std::size_t size) {
    sockaddr_storage storage{};
    if (!port || detail::parseAddress(address, port, storage) < 0) {
        return reportError(UV_EINVAL);
    }
    return sendDatagram(reinterpret_cast<const sockaddr *>(&storage), data, size);
}

void UVSourceUdpServer::onDatagram(const char *data, std::size_t size, const sockaddr *sender) {
    if (!m_dataCallback) {
        return;
    }
    char address[INET6_ADDRSTRLEN];
    const int status =
        sender->sa_family == AF_INET
            ? uv_ip4_name(reinterpret_cast<const sockaddr_in *>(sender), address, sizeof(address))
            : uv_ip6_name(reinterpret_cast<const sockaddr_in6 *>(sender), address, sizeof(address));
    if (status < 0) {
        reportError(status);
        return;
    }
    auto keepAlive = shared_from_this();
    m_dataCallback(data, size, address, detail::addressPort(sender));
}

void UVSourceUdpServer::close() {
    m_enabled = false;
    cleanup();
}

void UVSourceUdpServer::setEnabled(bool enabled) {
    if (!enabled) {
        close();
    } else if (!isEnabled() && !m_address.empty()) {
        bind(m_address, m_port);
    }
}

} // namespace uvloop
