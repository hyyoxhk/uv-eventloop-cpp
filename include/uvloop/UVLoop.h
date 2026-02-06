#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <queue>

#include <uv.h>

namespace uvloop {

class UVLoop : public std::enable_shared_from_this<UVLoop> {
public:
    UVLoop();
    ~UVLoop();

    UVLoop(const UVLoop &) = delete;
    UVLoop &operator=(const UVLoop &) = delete;

    uv_loop_t *nativeHandle() noexcept { return &m_loop; }

    // Execute a function in the loop thread soon.
    void post(std::function<void()> fn);

    // Request uv_stop; safe from other threads.
    void requestStop();

private:
    static void walkCloseCb(uv_handle_t *handle, void *arg);
    static void asyncCb(uv_async_t *h);
    void drainPosted();

    uv_loop_t m_loop{};
    uv_async_t m_async{};

    std::mutex m_mutex;
    std::queue<std::function<void()>> m_posted;
    bool m_stopping{false};
};

} // namespace uvloop

