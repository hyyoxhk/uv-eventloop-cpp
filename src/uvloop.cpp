#include "uvloop/uvloop.h"

#include <cstdlib>
#include <stdexcept>

namespace uvloop {

UVLoop::UVLoop() {
    if (uv_loop_init(&m_loop) != 0) {
        throw std::runtime_error("uv_loop_init failed");
    }
    m_async.data = this;
    if (uv_async_init(&m_loop, &m_async, &UVLoop::asyncCb) != 0) {
        uv_loop_close(&m_loop);
        throw std::runtime_error("uv_async_init failed");
    }
}

UVLoop::~UVLoop() {
    // Close and detach all handles.
    uv_walk(&m_loop, &UVLoop::walkCloseCb, this);

    // Keep running until all close callbacks complete.
    while (uv_run(&m_loop, UV_RUN_DEFAULT) != 0) {
    }

    uv_loop_close(&m_loop);
}

void UVLoop::walkCloseCb(uv_handle_t *handle, void *arg) {
    if (!handle || uv_is_closing(handle)) {
        return;
    }
    // For internal async_ which is embedded in UVLoop, close without callback.
    // For other handles created by this library, we allocate with calloc and
    // thus can free them in the close callback.
    auto *self = static_cast<UVLoop *>(arg);
    if (self && handle == reinterpret_cast<uv_handle_t *>(&self->m_async)) {
        uv_close(handle, nullptr);
        return;
    }

    uv_close(handle, [](uv_handle_t *h) { std::free(h); });
}

void UVLoop::post(std::function<void()> fn) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_posted.push(std::move(fn));
    }
    uv_async_send(&m_async);
}

void UVLoop::requestStop() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stopping = true;
    }
    uv_async_send(&m_async);
}

void UVLoop::asyncCb(uv_async_t *h) {
    auto *self = static_cast<UVLoop *>(h->data);
    self->drainPosted();
}

void UVLoop::drainPosted() {
    std::queue<std::function<void()>> q;
    bool stopping = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        q.swap(m_posted);
        stopping = m_stopping;
        m_stopping = false;
    }

    while (!q.empty()) {
        auto fn = std::move(q.front());
        q.pop();
        if (fn) {
            fn();
        }
    }

    if (stopping) {
        uv_stop(&m_loop);
    }
}

} // namespace uvloop

