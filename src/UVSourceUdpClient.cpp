#include "UVSourceUdpClient.h"

#include "UVLoop.h"

namespace uvloop {

bool UVSourceUdpClient::connect(const std::string &address, std::uint16_t port) {
    close();
    const int status = open(m_loop->nativeHandle(), address, port, Mode::Connect);
    if (status < 0) {
        return reportError(status);
    }
    m_enabled = true;
    return true;
}

bool UVSourceUdpClient::send(const char *data, std::size_t size) {
    return sendDatagram(nullptr, data, size);
}

void UVSourceUdpClient::onDatagram(const char *data, std::size_t size, const sockaddr *) {
    auto keepAlive = shared_from_this();
    if (m_dataCallback) {
        m_dataCallback(data, size);
    }
}

void UVSourceUdpClient::close() {
    m_enabled = false;
    cleanup();
}

void UVSourceUdpClient::setEnabled(bool enabled) {
    if (!enabled) {
        close();
    } else if (!isEnabled() && !m_address.empty()) {
        connect(m_address, m_port);
    }
}

} // namespace uvloop
