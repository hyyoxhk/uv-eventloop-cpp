#include "UVEventLoop.h"

#include <cstdio>
#include <string_view>
#include <uv.h>

using namespace uvloop;

int main() {
    UVEventLoop loop;
    auto client = loop.createUdpClient();
    constexpr std::string_view message = "hello from UDP client";
    bool verified = false;

    client->setErrorCallback([&](int status) {
        std::fprintf(stderr, "UDP client error: %s\n", uv_strerror(status));
        loop.exit();
    });
    client->setDataCallback([&](const char *data, std::size_t size) {
        verified = std::string_view(data, size) == message;
        std::puts(verified ? "client: echo verified" : "client: unexpected reply");
        loop.exit();
    });

    if (!client->connect("127.0.0.1", 9001) || !client->send(message.data(), message.size())) {
        return 1;
    }

    // UDP does not guarantee delivery or a reply.
    auto timeout = loop.addTimeEvent([&] {
        std::fputs("client: echo timed out\n", stderr);
        loop.exit();
        return false;
    });
    timeout->setTimeoutMs(3000);
    timeout->setEnabled(true);
    return loop.exec() && verified ? 0 : 1;
}
