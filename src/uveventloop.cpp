#include "uvloop/uveventloop.h"

#include "uvloop/uvloop.h"
#include "uvloop/uvsourcedefer.h"
#include "uvloop/uvsourceexit.h"
#include "uvloop/uvsourceio.h"
#include "uvloop/uvsourcepost.h"
#include "uvloop/uvsourcetime.h"

#include <uv.h>

namespace uvloop {

UVEventLoop::UVEventLoop() : m_loop(std::make_shared<UVLoop>()) {}

bool UVEventLoop::exec() {
    const int r = uv_run(m_loop->nativeHandle(), UV_RUN_DEFAULT);

    // Fire exit events after loop quits.
    for (auto it = m_exitEvents.begin(); it != m_exitEvents.end();) {
        if (auto ev = it->lock()) {
            ev->trigger();
            ++it;
        } else {
            it = m_exitEvents.erase(it);
        }
    }

    return r >= 0;
}

void UVEventLoop::exit() { m_loop->requestStop(); }

std::shared_ptr<EventSourceIO> UVEventLoop::addIOEvent(int fd, int flags,
                                                       IOCallback callback) {
    return std::make_shared<UVSourceIO>(m_loop, fd, flags, std::move(callback));
}

std::shared_ptr<EventSourceTime> UVEventLoop::addTimeEvent(TimeCallback callback) {
    return std::make_shared<UVSourceTime>(m_loop, std::move(callback));
}

std::shared_ptr<EventSource> UVEventLoop::addExitEvent(EventCallback callback) {
    auto src = std::make_shared<UVSourceExit>(m_loop, std::move(callback));
    m_exitEvents.emplace_back(src);
    return src;
}

std::shared_ptr<EventSource> UVEventLoop::addDeferEvent(TimeCallback callback) {
    return std::make_shared<UVSourceDefer>(m_loop, std::move(callback));
}

std::shared_ptr<EventSource> UVEventLoop::addPostEvent(EventCallback callback) {
    return std::make_shared<UVSourcePost>(m_loop, std::move(callback));
}

} // namespace uvloop

