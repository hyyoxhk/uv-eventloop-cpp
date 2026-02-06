#include "uvloop/uvsourcepost.h"

#include "uvloop/uvloop.h"

#include <cstdlib>

namespace uvloop {

UVSourcePost::UVSourcePost(std::shared_ptr<UVLoop> loop, EventCallback callback)
    : EventSource(std::move(loop)), callback_(std::move(callback)) {
    setEnabled(true);
    post();
}

UVSourcePost::~UVSourcePost() = default;

bool UVSourcePost::setup(uv_loop_t *loop) {
    auto *async = static_cast<uv_async_t *>(std::calloc(1, sizeof(uv_async_t)));
    if (!async) {
        return false;
    }
    handle_ = reinterpret_cast<uv_handle_t *>(async);
    handle_->data = this;

    if (int err = uv_async_init(loop, async, &UVSourcePost::asyncCb); err < 0) {
        std::free(async);
        handle_ = nullptr;
        return false;
    }
    return true;
}

void UVSourcePost::setEnabled(bool enabled) {
    if (!enabled) {
        enabled_.store(false);
        cleanup();
        return;
    }
    if (!isEnabled()) {
        enabled_.store(true);
    }
    if (!handle_ && !setup(loop_->nativeHandle())) {
        enabled_.store(false);
    }
}

void UVSourcePost::post() {
    if (!isEnabled() || !handle_) {
        return;
    }
    uv_async_send(reinterpret_cast<uv_async_t *>(handle_));
}

void UVSourcePost::asyncCb(uv_async_t *handle) {
    auto *self = static_cast<UVSourcePost *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    // One-shot by default.
    self->enabled_.store(false);
    if (self->callback_) {
        self->callback_();
    }
    self->cleanup();
}

} // namespace uvloop

