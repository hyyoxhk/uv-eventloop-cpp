#include "UVEventLoop.h"

#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <uv.h>

using namespace uvloop;

static constexpr char host[] = "127.0.0.1";

static void check(bool ok, const char *what) {
    if (!ok) {
        std::fprintf(stderr, "TCP test failed: %s\n", what);
        std::exit(1);
    }
}

static void retryAndEcho() {
    UVEventLoop loop;
    auto server = loop.createTcpServer();
    auto client = loop.createTcpClient();
    auto refused = loop.createTcpServer();
    std::shared_ptr<EventSourceTcpConnection> peer;
    std::string message(256 * 1024, 'x'), reply;
    message[100] = '\0';
    int errors = 0;
    bool peerClosed = false, clientClosed = false;

    check(server->listen(host, 0) && server->isEnabled(), "listen");
    const auto port = server->port();
    server->setEnabled(false);
    check(!server->isEnabled() && !server->port(), "disable server");
    server->setEnabled(true);
    check(server->isEnabled() && server->port() == port, "resume listener");

    auto unexpected = [](int status) { check(false, uv_strerror(status)); };
    server->setErrorCallback(unexpected);
    server->setNewConnectionCallback([&](auto connection) {
        peer = connection;
        peer->setErrorCallback(unexpected);
        peer->setDataCallback(
            [&](const char *data, std::size_t size) { check(peer->write(data, size), "echo"); });
        peer->setClosedCallback([&] {
            check(!peerClosed, "single peer close");
            peerClosed = true;
            peer.reset();
            if (clientClosed) {
                loop.exit();
            }
        });
    });
    client->setErrorCallback([&](int status) {
        check(status == UV_ECONNREFUSED && ++errors == 1, "expected one refusal");
        check(!client->isEnabled() && !client->connection(), "reset before callback");
        check(client->connect(host, port), "retry from error callback");
    });
    client->setConnectedCallback([&] {
        auto connection = client->connection();
        check(client->isEnabled() && connection && connection->isEnabled(), "connected state");
        connection->setErrorCallback(unexpected);
        connection->setClosedCallback([&] {
            check(!clientClosed, "single client close");
            clientClosed = true;
            if (peerClosed) {
                loop.exit();
            }
        });
        connection->setDataCallback([&](const char *data, std::size_t size) {
            reply.append(data, size);
            if (reply.size() >= message.size()) {
                check(reply == message, "binary echo");
                auto active = client->connection();
                active->close();
                active->close();
                check(!clientClosed && !client->isEnabled() && !client->connection(),
                      "reset before asynchronous close notification");
                check(!active->write("x", 1), "reject write after close");
                std::weak_ptr<EventSourceTcpConnection> weak = active;
                active.reset();
                check(!weak.expired(), "retain connection until data callback returns");
            }
        });
        check(!connection->write("x", std::numeric_limits<std::size_t>::max()), "oversized write");
        auto copy = message;
        check(connection->write(copy.data(), copy.size()), "write");
        copy.assign(copy.size(), 'y');
    });

    check(refused->listen(host, 0), "reserve port");
    const auto unused = refused->port();
    refused->close();
    check(client->connect(host, unused), "start connect");
    client->setEnabled(false);
    client->setEnabled(true);
    check(client->isEnabled() && !client->connection(), "connecting state");
    check(loop.exec() && errors == 1 && peerClosed && clientClosed && reply == message,
          "close notifications");
}

static void shutdownAfterExit() {
    std::weak_ptr<EventSourceTcpServer> listener;
    std::weak_ptr<EventSourceTcpClient> pending;
    {
        UVEventLoop loop;
        auto server = loop.createTcpServer();
        auto client = loop.createTcpClient();
        listener = server;
        pending = client;
        check(server->listen(host, 0), "listen before exit");
        auto stop = loop.addPostEvent([&] { loop.exit(); });
        check(loop.exec(), "exit");
        check(client->connect(host, server->port()), "pending connect");
        server->close();
    }
    check(listener.expired() && pending.expired(), "release sources without running again");
}

int main() {
    retryAndEcho();
    shutdownAfterExit();
}
