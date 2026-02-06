#include "uvloop/uvsourcetime.h"

#include "uvloop/uvloop.h"

#include <cstdlib>

namespace uvloop {

UVSourceTime::UVSourceTime(std::shared_ptr<UVLoop> loop, TimeCallback callback)
    : EventSourceTime(std::move(loop)), callback_(std::move(callback)) {
    // Default disabled; caller can configure timeout/repeat then enable.
    enabled_.store(false);
}

UVSourceTime::~UVSourceTime() = default;

void UVSourceTime::setTimeoutMs(uint64_t timeoutMs) {
    if (timeoutMs_ == timeoutMs) {
        return;
    }
    timeoutMs_ = timeoutMs;
    if (isEnabled()) {
        reset();
    }
}

void UVSourceTime::setRepeatMs(uint64_t repeatMs) {
    if (repeatMs_ == repeatMs) {
        return;
    }
    repeatMs_ = repeatMs;
    if (isEnabled()) {
        reset();
    }
}

bool UVSourceTime::setup(uv_loop_t *loop) {
    auto *timer = static_cast<uv_timer_t *>(std::calloc(1, sizeof(uv_timer_t)));
    if (!timer) {
        return false;
    }
    handle_ = reinterpret_cast<uv_handle_t *>(timer);
    handle_->data = this;

    if (int err = uv_timer_init(loop, timer); err < 0) {
        std::free(timer);
        handle_ = nullptr;
        return false;
    }

    if (int err = uv_timer_start(timer, &UVSourceTime::timerCb, timeoutMs_, repeatMs_);
        err < 0) {
        cleanup();
        return false;
    }
    return true;
}

void UVSourceTime::reset() {
    cleanup();
    if (!setup(loop_->nativeHandle())) {
        enabled_.store(false);
    }
}

void UVSourceTime::setEnabled(bool enabled) {
    if (!enabled) {
        enabled_.store(false);
        cleanup();
        return;
    }
    if (!isEnabled()) {
        enabled_.store(true);
    }
    reset();
}

void UVSourceTime::timerCb(uv_timer_t *handle) {
    auto *self = static_cast<UVSourceTime *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    bool keep = true;
    if (self->callback_) {
        keep = self->callback_();
    }

    if (!keep) {
        self->setEnabled(false);
        return;
    }

    // For oneshot timers, libuv won't re-fire; re-arm to emulate "keep running".
    if (self->repeatMs_ == 0 && self->isEnabled()) {
        uv_timer_start(handle, &UVSourceTime::timerCb, self->timeoutMs_, 0);
    }
}

} // namespace uvloop

