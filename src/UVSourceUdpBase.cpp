#include "UVSourceUdpBase.h"

#include "SocketUtils.h"

#include <cstdlib>
#include <cstring>

namespace uvloop {

int UVSourceUdpBase::open(uv_loop_t *loop, const std::string &address, std::uint16_t port,
                          Mode mode) {
    sockaddr_storage storage{};
    int status = detail::parseAddress(address, port, storage);
    if (status < 0 || (mode == Mode::Connect && !port)) {
        return UV_EINVAL;
    }
    auto *udp = static_cast<uv_udp_t *>(std::calloc(1, sizeof(uv_udp_t)));
    if (!udp) {
        return UV_ENOMEM;
    }
    status = uv_udp_init(loop, udp);
    if (status < 0) {
        std::free(udp);
        return status;
    }
    m_handle = reinterpret_cast<uv_handle_t *>(udp);
    udp->data = this;
    auto *addr = reinterpret_cast<sockaddr *>(&storage);
    status = mode == Mode::Bind ? uv_udp_bind(udp, addr, 0) : uv_udp_connect(udp, addr);
    if (status == 0 && port == 0) {
        int length = sizeof(storage);
        status = uv_udp_getsockname(udp, addr, &length);
        port = detail::addressPort(addr);
    }
    if (status == 0) {
        auto allocate = [](uv_handle_t *, std::size_t, uv_buf_t *buffer) {
            constexpr unsigned capacity = 65536;
            auto *data = static_cast<char *>(std::malloc(capacity));
            *buffer = uv_buf_init(data, data ? capacity : 0);
        };
        status = uv_udp_recv_start(udp, allocate, recvCb);
    }
    if (status < 0) {
        cleanup();
        return status;
    }
    m_address = address;
    m_port = port;
    return 0;
}

void UVSourceUdpBase::recvCb(uv_udp_t *handle, ssize_t size, const uv_buf_t *buffer,
                             const sockaddr *sender, unsigned flags) {
    std::unique_ptr<char, decltype(&std::free)> data(buffer->base, std::free);
    auto *self = static_cast<UVSourceUdpBase *>(handle->data);
    if (!self) {
        return;
    }
    if (size < 0) {
        self->reportError(static_cast<int>(size));
    } else if (flags & UV_UDP_PARTIAL) {
        self->reportError(UV_EMSGSIZE);
    } else if (sender) {
        // A zero-length datagram has a sender. An empty read has none.
        self->onDatagram(data.get(), static_cast<std::size_t>(size), sender);
    }
}

bool UVSourceUdpBase::sendDatagram(const sockaddr *address, const char *data, std::size_t size) {
    if (!m_handle || (!data && size)) {
        return false;
    }
    // The UDP length includes its eight-byte header.
    if (size > 65535 - 8) {
        return reportError(UV_EMSGSIZE);
    }
    auto *request = static_cast<uv_udp_send_t *>(std::malloc(sizeof(uv_udp_send_t) + size));
    if (!request) {
        return reportError(UV_ENOMEM);
    }
    auto buffer = uv_buf_init(reinterpret_cast<char *>(request + 1), static_cast<unsigned>(size));
    if (size) {
        std::memcpy(buffer.base, data, size);
    }
    auto done = [](uv_udp_send_t *req, int status) {
        auto *self = static_cast<UVSourceUdpBase *>(req->handle->data);
        std::free(req);
        if (self && status < 0) {
            self->reportError(status);
        }
    };
    const int status =
        uv_udp_send(request, reinterpret_cast<uv_udp_t *>(m_handle), &buffer, 1, address, done);
    if (status < 0) {
        std::free(request);
        return reportError(status);
    }
    return true;
}

bool UVSourceUdpBase::reportError(int status) {
    if (auto callback = m_errorCallback) {
        callback(status);
    }
    return false;
}

} // namespace uvloop
