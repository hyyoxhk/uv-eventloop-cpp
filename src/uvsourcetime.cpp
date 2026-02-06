#include "uvloop/uvsourcetime.h"

#include "uvloop/uvloop.h"

#include <cstdlib>

namespace uvloop {

UVSourceTime::UVSourceTime(std::shared_ptr<UVLoop> loop, TimeCallback callback)
    : EventSourceTime(std::move(loop)), m_callback(std::move(callback)) {
    // Default disabled; caller can configure timeout/repeat then enable.
    m_enabled.store(false);
}

UVSourceTime::~UVSourceTime() = default;

void UVSourceTime::setTimeoutMs(uint64_t timeoutMs) {
    if (m_timeoutMs == timeoutMs) {
        return;
    }
    m_timeoutMs = timeoutMs;
    if (isEnabled()) {
        reset();
    }
}

void UVSourceTime::setRepeatMs(uint64_t repeatMs) {
    if (m_repeatMs == repeatMs) {
        return;
    }
    m_repeatMs = repeatMs;
    if (isEnabled()) {
        reset();
    }
}

bool UVSourceTime::setup(uv_loop_t *loop) {
    auto *timer = static_cast<uv_timer_t *>(std::calloc(1, sizeof(uv_timer_t)));
    if (!timer) {
        return false;
    }
    m_handle = reinterpret_cast<uv_handle_t *>(timer);
    m_handle->data = this;

    if (int err = uv_timer_init(loop, timer); err < 0) {
        std::free(timer);
        m_handle = nullptr;
        return false;
    }

    if (int err =
            uv_timer_start(timer, &UVSourceTime::timerCb, m_timeoutMs, m_repeatMs);
        err < 0) {
        cleanup();
        return false;
    }
    return true;
}

void UVSourceTime::reset() {
    cleanup();
    if (!setup(m_loop->nativeHandle())) {
        m_enabled.store(false);
    }
}

void UVSourceTime::setEnabled(bool enabled) {
    if (!enabled) {
        m_enabled.store(false);
        cleanup();
        return;
    }
    if (!isEnabled()) {
        m_enabled.store(true);
    }
    reset();
}

void UVSourceTime::timerCb(uv_timer_t *handle) {
    auto *self = static_cast<UVSourceTime *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    bool keep = true;
    if (self->m_callback) {
        keep = self->m_callback();
    }

    if (!keep) {
        self->setEnabled(false);
        return;
    }

    // For oneshot timers, libuv won't re-fire; re-arm to emulate "keep running".
    if (self->m_repeatMs == 0 && self->isEnabled()) {
        uv_timer_start(handle, &UVSourceTime::timerCb, self->m_timeoutMs, 0);
    }
}

} // namespace uvloop

