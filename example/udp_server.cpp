#include "UVEventLoop.h"

#include <cstdio>
#include <uv.h>

using namespace uvloop;

int main() {
    UVEventLoop loop;
    auto server = loop.createUdpServer();
    server->setErrorCallback(
        [](int status) { std::fprintf(stderr, "UDP server error: %s\n", uv_strerror(status)); });
    server->setDataCallback(
        [&](const char *data, std::size_t size, const std::string &address, std::uint16_t port) {
            std::printf("server: received %zu bytes from %s:%u\n", size, address.c_str(), port);
            server->sendTo(address, port, data, size);
        });

    if (!server->bind("127.0.0.1", 9001)) {
        return 1;
    }
    std::printf("server: bound to 127.0.0.1:%u\n", server->port());
    return loop.exec() ? 0 : 1;
}
