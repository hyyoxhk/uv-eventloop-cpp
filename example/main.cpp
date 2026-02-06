#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <thread>
#include <unistd.h>

#include "uvloop/IOEventFlag.h"
#include "uvloop/UVEventLoop.h"

using namespace uvloop;

static void setNonBlocking(int fd) {
    const int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }
}

int main() {
    UVEventLoop loop;

    // 退出事件：loop 退出后触发一次
    auto exitEvent = loop.addExitEvent([] { std::puts("exit event fired"); });

    // post 事件：投递到 loop 线程，执行一次
    auto postEvent =
        loop.addPostEvent([] { std::puts("post event fired (one-shot)"); });

    // defer 事件：loop 空闲时反复执行，返回 false 停止
    int deferCount = 0;
    auto deferEvent = loop.addDeferEvent([&] {
        ++deferCount;
        if (deferCount == 1) {
            std::puts("defer event: start (idle)");
        }
        return deferCount < 3;
    });

    // IO 事件：用 pipe 模拟可读 fd（便于示例稳定运行）
    int fds[2] = {-1, -1};
    if (::pipe(fds) != 0) {
        std::perror("pipe");
        return 1;
    }
    const int readFd = fds[0];
    const int writeFd = fds[1];
    setNonBlocking(readFd);

    auto ioEvent = loop.addIOEvent(readFd, IOEventFlagIn, [&](int fd, int revents) {
        if (revents & IOEventFlagErr) {
            std::puts("io error");
            loop.exit();
            return;
        }
        if (!(revents & IOEventFlagIn)) {
            return;
        }
        char buf[256];
        const ssize_t n = ::read(fd, buf, sizeof(buf) - 1);
        if (n <= 0) {
            if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                return;
            }
            loop.exit();
            return;
        }
        buf[n] = '\0';
        std::string s(buf);
        std::printf("io read: %s", s.c_str());
    });

    // time 事件：每 200ms 往 pipe 写一次，写够 5 次后退出 loop
    int tick = 0;
    auto timer = loop.addTimeEvent([&] {
        const std::string msg = "ping " + std::to_string(++tick) + "\n";
        (void)::write(writeFd, msg.data(), msg.size());
        if (tick >= 5) {
            loop.exit();
            return false;
        }
        return true;
    });
    timer->setTimeoutMs(200);
    timer->setRepeatMs(200);
    timer->setEnabled(true);

    // async 事件：从其他线程触发
    int asyncCount = 0;
    auto asyncEvent = loop.addAsyncEvent([&] {
        std::printf("async fired %d\n", ++asyncCount);
    });
    std::thread t([asyncEvent] {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        asyncEvent->send();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        asyncEvent->send();
    });

    std::puts("uvloop example running.");
    const bool ok = loop.exec();

    t.join();

    ::close(readFd);
    ::close(writeFd);

    return ok ? 0 : 1;
}

