# UVLoop

UVLoop 是基于 libuv 的 C++17 事件循环库。通过 `uvloop::UVEventLoop`，可以监听文件描述符的就绪事件、设置定时器、从其他线程通知循环，也可以注册空闲、单次投递和退出回调。

## 构建并运行示例

需要 C++17 编译器、CMake 3.16 或更高版本、pkg-config，以及提供 `libuv.pc` 的 libuv 开发包。示例使用 POSIX 管道，可在 Linux 上从仓库根目录运行：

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

## 许可证

本项目采用 [MIT 许可证](LICENSE)。

