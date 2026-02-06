#pragma once

#include <condition_variable>
#include <cstdint>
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

    uv_loop_t *nativeHandle() noexcept { return &loop_; }

    // Execute a function in the loop thread soon.
    void post(std::function<void()> fn);

    // Request uv_stop; safe from other threads.
    void requestStop();

private:
    static void walkCloseCb(uv_handle_t *handle, void *arg);
    static void asyncCb(uv_async_t *h);
    void drainPosted();

    uv_loop_t loop_{};
    uv_async_t async_{};

    std::mutex mutex_;
    std::queue<std::function<void()>> posted_;
    bool stopping_{false};
};

} // namespace uvloop

