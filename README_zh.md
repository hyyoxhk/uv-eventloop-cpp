# UVLoop

UVLoop 是基于 libuv 的 C++17 事件循环库。通过 `uvloop::UVEventLoop`，可以监听文件描述符的就绪事件、设置定时器、从其他线程通知循环，也可以注册空闲、单次投递和退出回调。

## 构建并运行示例

需要 C++17 编译器、CMake 3.16 或更高版本、pkg-config，以及提供 `libuv.pc` 的 libuv 1.27.0 或更高版本开发包。示例使用 POSIX 管道，可在 Linux 上从仓库根目录运行：

```sh
cmake -S . -B build
cmake --build build
./build/uvloop_example
```

示例用定时器每隔 200 毫秒向管道写入消息，同时从另一个线程发送异步通知。第五次写入后，示例请求退出循环。完整代码见 [example/main.cpp](example/main.cpp)。

## 在 CMake 项目中使用

假设本仓库位于应用的 `third_party/uvloop` 目录，且应用已有名为 `app` 的目标：

```cmake
set(UVLOOP_BUILD_EXAMPLE OFF CACHE BOOL "Build uvloop example")
add_subdirectory(third_party/uvloop)
target_link_libraries(app PRIVATE uvloop)
```

下面的程序在 100 毫秒后退出。调用方需要保存注册函数返回的事件源，使其在等待回调期间保持有效。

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

## TCP 服务端与客户端

先运行 `./build/uvloop_tcp_server`，再在另一个终端运行 `./build/uvloop_tcp_client`。两个程序使用 `127.0.0.1:9000`。运行 `ctest --test-dir build --output-on-failure` 可验证 TCP 连接的生命周期。

`createTcpServer()` 和 `createTcpClient()` 分别返回 `std::shared_ptr<EventSourceTcpServer>` 和 `std::shared_ptr<EventSourceTcpClient>`。请在事件循环线程上操作，地址使用 IPv4 或 IPv6 地址字符串。

- [服务端](example/tcp_server.cpp) 先调用 `setNewConnectionCallback()` 注册回调，再调用 `listen(ip, port)`。传入端口 `0` 时，通过 `port()` 获取系统分配的端口。每条需要继续使用的连接都要保存对应的智能指针。
- [客户端](example/tcp_client.cpp) 先调用 `setConnectedCallback()` 注册回调，再调用 `connect(ip, port)`。返回 `true` 表示已发起连接。连接成功前和关闭后，`connection()` 均返回空指针。连接失败时可在客户端的错误回调中直接重试。
- 对服务端或客户端调用 `setEnabled(false)` 会关闭当前监听或连接，调用 `setEnabled(true)` 可复用上次配置。已经关闭的单条连接无法重新启用。

连接建立后自动读取数据。`setDataCallback()` 注册的回调可能分多次收到一条消息，数据指针只在本次回调期间有效。`write(data, size)` 在返回前复制数据。

服务端、客户端和每条连接都可以独立设置 `setErrorCallback()`。主动调用 `close()` 或收到对端的 EOF 后，事件循环在 libuv 完成句柄关闭时触发 `setClosedCallback()` 注册的回调。正常 EOF 不会触发错误回调。

## UDP 服务端与客户端

先运行 `./build/uvloop_udp_server`，再在另一个终端运行 `./build/uvloop_udp_client`。[服务端](example/udp_server.cpp) 在 `127.0.0.1:9001` 回显数据报，[客户端](example/udp_client.cpp) 最多等待 3 秒。

- 用 `loop.createUdpServer()` 创建服务端，调用 `setDataCallback()` 注册回调，再调用 `bind(ip, port)`。传入端口 `0` 时，通过 `server->port()` 获取系统分配的端口。回调接收 `(data, size, address, port)`，可直接用 `server->sendTo(address, port, data, size)` 回复发送方。
- 用 `loop.createUdpClient()` 创建客户端，调用 `setDataCallback()` 注册接收 `(data, size)` 的回调，再调用 `connect(ip, port)` 和 `send(data, size)`。UDP 的 `connect()` 在本地指定对端，无法确认服务端是否在监听。

两端均支持 IPv4 和 IPv6 地址字符串。每次接收回调对应一条数据报，包括空数据报。数据指针仅在回调期间有效。发送时会复制数据，返回 `true` 表示已提交发送。通过 `setErrorCallback()` 接收 libuv 错误码。调用 `close()` 停止收发，调用 `setEnabled(true)` 可复用上次成功的配置。

## 许可证

本项目采用 [MIT 许可证](LICENSE)。

