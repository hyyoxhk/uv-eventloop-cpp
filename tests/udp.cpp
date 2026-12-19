#include "UVEventLoop.h"

#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <string_view>
#include <uv.h>

using namespace uvloop;

static void check(bool ok, const char *what) {
    if (!ok) {
        std::fprintf(stderr, "UDP test failed: %s\n", what);
        std::exit(1);
    }
}

static void echo(const std::string &host) {
    UVEventLoop loop;
    auto server = loop.createUdpServer();
    auto first = loop.createUdpClient();
    auto second = loop.createUdpClient();
    const auto unexpected = [](int status) { check(false, uv_strerror(status)); };
    int bindError = 0;
    server->setErrorCallback([&](int status) { bindError = status; });
    if (!server->bind(host, 0)) {
        if (host == "::1" && (bindError == UV_EAFNOSUPPORT || bindError == UV_EADDRNOTAVAIL)) {
            std::puts("IPv6 loopback unavailable, skipping IPv6 echo");
            return;
        }
        unexpected(bindError);
    }
    server->setErrorCallback(unexpected);
    first->setErrorCallback(unexpected);
    second->setErrorCallback(unexpected);
    check(server->isEnabled(), "bind");
    const auto port = server->port();
    server->setEnabled(false);
    check(port && !server->port() && !server->isEnabled(), "disable server");
    server->setEnabled(true);
    check(server->port() == port, "resume server");

    int datagrams = 0;
    std::uint16_t sender = 0;
    server->setDataCallback([&](const char *data, std::size_t size, const std::string &address,
                                std::uint16_t sourcePort) {
        check(address == host && sourcePort && sourcePort != sender, "sender address and port");
        sender = sourcePort;
        ++datagrams;
        check(server->sendTo(address, sourcePort, data, size), "reply to sender");
    });

    bool binary = false, empty = false;
    const std::string payload("udp\0test", 8);
    first->setDataCallback([&](const char *data, std::size_t size) {
        check(!binary && std::string_view(data, size) == payload, "binary payload");
        binary = true;
        std::weak_ptr<EventSourceUdpClient> weak = first;
        first.reset();
        check(!weak.expired(), "hold source while dispatching");
        if (empty) {
            loop.exit();
        }
    });
    second->setDataCallback([&](const char *, std::size_t size) {
        check(!empty && size == 0, "empty datagram");
        empty = true;
        second->close();
        second->close();
        if (binary) {
            loop.exit();
        }
    });
    check(first->connect(host, port) && second->connect(host, port), "select peers");
    first->setEnabled(false);
    check(!first->send("x", 1), "disabled client");
    first->setEnabled(true);
    auto copy = payload;
    check(first->isEnabled() && first->send(copy.data(), copy.size()), "send binary");
    copy.assign(copy.size(), 'x');
    check(second->send(nullptr, 0), "send empty datagram");
    check(loop.exec() && binary && empty && datagrams == 2, "two separate replies");
}

static void errorsAndShutdown() {
    UVEventLoop loop;
    auto server = loop.createUdpServer();
    auto client = loop.createUdpClient();
    auto duplicate = loop.createUdpServer();
    int error = 0;
    auto record = [&](int status) { error = status; };
    server->setErrorCallback(record);
    client->setErrorCallback(record);
    duplicate->setErrorCallback(record);
    constexpr char host[] = "127.0.0.1";
    check(!server->bind("invalid", 0) && error == UV_EINVAL, "invalid address");
    check(server->bind(host, 0), "recover from failed bind");
    check(!duplicate->bind(host, server->port()) && error == UV_EADDRINUSE, "port in use");
    check(!client->connect(host, 0) && !client->isEnabled(), "invalid peer");
    check(client->connect(host, server->port()), "recover from failed connect");
    check(!client->send(nullptr, 1), "reject missing payload");
    check(!client->send("x", std::numeric_limits<std::size_t>::max()) && error == UV_EMSGSIZE,
          "reject oversized payload before copying");

    error = 0;
    check(client->send("queued", 6), "queue before closing");
    client->close();
    server->close();
    auto stop = loop.addPostEvent([&] { loop.exit(); });
    check(loop.exec() && !error, "suppress callbacks after close");
}

int main() {
    echo("127.0.0.1");
    echo("::1");
    errorsAndShutdown();
}
