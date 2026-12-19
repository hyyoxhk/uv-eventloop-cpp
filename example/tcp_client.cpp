#include "UVEventLoop.h"

#include <cstdio>
#include <memory>
#include <string>

#include <uv.h>

using namespace uvloop;

int main() {
    UVEventLoop loop;
    auto client = loop.createTcpClient();
    std::shared_ptr<EventSourceTcpConnection> connection;
    constexpr char message[] = "hello from UVTcpClient";
    std::string reply;
    int exitCode = 1;

    client->setErrorCallback([&](int status) {
        std::fprintf(stderr, "TCP client error: %s (%d)\n", uv_strerror(status), status);
        loop.exit();
    });
    client->setConnectedCallback([&] {
        std::puts("client: connected to 127.0.0.1:9000");
        connection = client->connection();
        connection->setClosedCallback([&] { loop.exit(); });
        connection->setDataCallback([&](const char *data, std::size_t size) {
            reply.append(data, size);
            if (reply.size() < sizeof(message) - 1) {
                return;
            }
            std::printf("client: received: %s\n", reply.c_str());
            if (reply == message) {
                std::puts("client: echo verified");
                exitCode = 0;
            }
            connection->close();
        });
        if (!connection->write(message, sizeof(message) - 1)) {
            std::fprintf(stderr, "Could not write to TCP server\n");
            loop.exit();
        }
    });

    if (!client->connect("127.0.0.1", 9000)) {
        std::fprintf(stderr, "Could not connect to 127.0.0.1:9000\n");
        return 1;
    }

    loop.exec();
    client->close();
    return exitCode;
}
