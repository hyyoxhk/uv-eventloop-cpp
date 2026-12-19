# UVLoop

UVLoop is a C++17 event loop library built on libuv. Use
`uvloop::UVEventLoop` to watch file descriptors for I/O readiness, schedule
timers, and wake the loop from another thread. You can also register idle,
one-shot, and exit callbacks.

## Build and run the example

You need a C++17 compiler, CMake 3.16 or later, pkg-config, and a libuv
development package (1.27.0 or later) that provides `libuv.pc`. The example uses a POSIX
pipe. On Linux, run the following commands from the repository root.

```sh
cmake -S . -B build
cmake --build build
./build/uvloop_example
```

The example writes to a pipe every 200 milliseconds while a worker thread
sends asynchronous notifications to the loop. After the fifth write, the
timer requests that the loop exit. See [example/main.cpp](example/main.cpp).

## Use UVLoop in a CMake project

If you keep UVLoop in `third_party/uvloop` and your application already
defines a target named `app`, add the following to its CMake configuration.

```cmake
set(UVLOOP_BUILD_EXAMPLE OFF CACHE BOOL "Build uvloop example")
add_subdirectory(third_party/uvloop)
target_link_libraries(app PRIVATE uvloop)
```

The program below starts a timer and exits after 100 milliseconds. Keep
the event source returned by `addTimeEvent()` alive until its callback runs.

```cpp
#include "UVEventLoop.h"

int main() {
    uvloop::UVEventLoop loop;
    auto timer = loop.addTimeEvent([&loop] {
        loop.exit();
        return false;
    });
    timer->setTimeoutMs(100);
    timer->setEnabled(true);
    return loop.exec() ? 0 : 1;
}
```

## TCP server and client

Run `./build/uvloop_tcp_server` and then `./build/uvloop_tcp_client` in
another terminal. The examples use `127.0.0.1:9000`. Run
`ctest --test-dir build --output-on-failure` to check the TCP lifecycle.

The factories return `std::shared_ptr<EventSourceTcpServer>` and
`std::shared_ptr<EventSourceTcpClient>`. Use both on the loop thread.
Numeric IPv4 and IPv6 addresses are supported.

- Call `server->setNewConnectionCallback(...)` before `listen(ip, port)`.
  Pass port `0` and use `server->port()` to get a system-assigned port.
  Keep a shared pointer to each accepted connection you want to use.
- Register `client->setConnectedCallback(...)` before `connect(ip, port)`.
  A true return value means the attempt started. `client->connection()`
  is null until connected and again after closing. You can retry from
  the client's error callback.
- Call `setEnabled(false)` to close a server or client. Calling
  `setEnabled(true)` reuses its last configuration. A closed connection
  itself cannot be reopened.

Each `EventSourceTcpConnection` reads automatically. The buffer passed to
`setDataCallback()` is valid only during the callback. A message may arrive
in several chunks. `write(data, size)` copies the data before returning.

Use `setErrorCallback()` on the server, client or individual connection.
After an explicit close or peer EOF, libuv finishes closing the handle
before the loop delivers `setClosedCallback()`. Normal EOF does not trigger
the error callback. See the [server](example/tcp_server.cpp) and
[client](example/tcp_client.cpp) for the complete examples.

## UDP server and client

Start `./build/uvloop_udp_server` and run `./build/uvloop_udp_client` in
another terminal. The [server](example/udp_server.cpp) echoes datagrams on
`127.0.0.1:9001`. The [client](example/udp_client.cpp) waits up to three
seconds for a reply.

- Use `loop.createUdpServer()`, register `setDataCallback()`, then call
  `bind(ip, port)`. For port `0`, use `server->port()` to get the assigned port.
  The callback receives `(data, size, address, port)`. Reply with
  `server->sendTo(address, port, data, size)`.
- Use `loop.createUdpClient()`, register `setDataCallback()` for `(data, size)`,
  then call `connect(ip, port)` and `send(data, size)`. UDP connect selects
  the peer locally. It cannot confirm that a server is listening.

Both endpoints accept numeric IPv4 and IPv6 addresses. Each callback receives
one datagram, including empty datagrams. The buffer is valid during the
callback. Sends copy the payload and return true when queued. Register
`setErrorCallback()` for libuv errors. Use `close()` to stop and
`setEnabled(true)` to reopen with the last successful configuration.

## License

UVLoop is available under the [MIT License](LICENSE).
