#pragma once

#include "EventSource.h"
#include "UVSourceBase.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace uvloop {

class UVSourceUdpBase : protected UVSourceBase {
protected:
    enum class Mode { Bind, Connect };

    int open(uv_loop_t *loop, const std::string &address, std::uint16_t port, Mode mode);
    bool sendDatagram(const sockaddr *address, const char *data, std::size_t size);
    bool reportError(int status);
    virtual void onDatagram(const char *data, std::size_t size, const sockaddr *sender) = 0;

    std::string m_address;
    std::uint16_t m_port = 0;
    UdpErrorCallback m_errorCallback;

private:
    static void recvCb(uv_udp_t *handle, ssize_t size, const uv_buf_t *buffer,
                       const sockaddr *sender, unsigned flags);
};

} // namespace uvloop
