# UVLoop

UVLoop is a C++17 event loop library built on libuv. Use
`uvloop::UVEventLoop` to watch file descriptors for I/O readiness, schedule
timers, and wake the loop from another thread. You can also register idle,
one-shot, and exit callbacks.

## Build and run the example

You need a C++17 compiler, CMake 3.16 or later, pkg-config, and a libuv
development package that provides `libuv.pc`. The example uses a POSIX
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

## License

UVLoop is available under the [MIT License](LICENSE).
