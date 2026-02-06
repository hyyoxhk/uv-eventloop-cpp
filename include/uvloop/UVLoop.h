#pragma once

#include <memory>
#include <mutex>

#include <uv.h>

namespace uvloop {

class UVLoop : public std::enable_shared_from_this<UVLoop> {
public:
    UVLoop();
    ~UVLoop();

    UVLoop(const UVLoop &) = delete;
    UVLoop &operator=(const UVLoop &) = delete;

    uv_loop_t *nativeHandle() noexcept { return &m_loop; }

    // Request uv_stop; safe from other threads.
    void requestStop();

private:
    static void walkCloseCb(uv_handle_t *handle, void *arg);
    static void asyncCb(uv_async_t *h);

    uv_loop_t m_loop{};
    uv_async_t m_async{};

    std::mutex m_mutex;
    bool m_stopping{false};
};

} // namespace uvloop

