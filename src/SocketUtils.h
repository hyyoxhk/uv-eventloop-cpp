#pragma once

#include <cstdint>
#include <cstdlib>
#include <string>
#include <uv.h>

namespace uvloop::detail {

inline int parseAddress(const std::string &ip, std::uint16_t port, sockaddr_storage &address) {
    if (uv_ip4_addr(ip.c_str(), port, reinterpret_cast<sockaddr_in *>(&address)) == 0) {
        return 0;
    }
    return uv_ip6_addr(ip.c_str(), port, reinterpret_cast<sockaddr_in6 *>(&address));
}

inline std::uint16_t addressPort(const sockaddr *address) {
    return address->sa_family == AF_INET
               ? ntohs(reinterpret_cast<const sockaddr_in *>(address)->sin_port)
               : ntohs(reinterpret_cast<const sockaddr_in6 *>(address)->sin6_port);
}

inline int initTcp(uv_loop_t *loop, uv_handle_t *&handle, void *owner) {
    auto *tcp = static_cast<uv_tcp_t *>(std::calloc(1, sizeof(uv_tcp_t)));
    if (!tcp) {
        return UV_ENOMEM;
    }
    const int status = uv_tcp_init(loop, tcp);
    if (status < 0) {
        std::free(tcp);
        return status;
    }
    tcp->data = owner;
    handle = reinterpret_cast<uv_handle_t *>(tcp);
    return 0;
}

} // namespace uvloop::detail
