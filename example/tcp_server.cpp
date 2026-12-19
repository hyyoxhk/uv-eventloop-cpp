#include "UVEventLoop.h"

#include <cstdio>
#include <memory>

using namespace uvloop;

int main() {
    UVEventLoop loop;
    auto server = loop.createTcpServer();
    std::shared_ptr<EventSourceTcpConnection> connection;

    server->setErrorCallback(
        [](int status) { std::fprintf(stderr, "TCP server error: %d\n", status); });
    server->setNewConnectionCallback([&](auto newConnection) {
        std::puts("server: client connected");
        connection = newConnection; // Keep the accepted connection alive.
        std::weak_ptr<EventSourceTcpConnection> weak = newConnection;
        newConnection->setDataCallback([weak](const char *data, std::size_t size) {
            if (auto conn = weak.lock()) {
                std::printf("server: received %zu bytes, echoing\n", size);
                conn->write(data, size);
            }
        });
        newConnection->setClosedCallback([] { std::puts("server: client disconnected"); });
    });

    if (!server->listen("127.0.0.1", 9000)) {
        std::fprintf(stderr, "Could not listen on 127.0.0.1:9000\n");
        return 1;
    }
    std::puts("server: listening on 127.0.0.1:9000");
    loop.exec();

    if (connection)
        connection->close();
    server->close();
    return 0;
}
