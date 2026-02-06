#include "uvloop/uvsourcedefer.h"

#include "uvloop/uvloop.h"

#include <cstdlib>

namespace uvloop {

UVSourceDefer::UVSourceDefer(std::shared_ptr<UVLoop> loop, TimeCallback callback)
    : EventSource(std::move(loop)), callback_(std::move(callback)) {
    setEnabled(true);
}

UVSourceDefer::~UVSourceDefer() = default;

bool UVSourceDefer::setup(uv_loop_t *loop) {
    auto *idle = static_cast<uv_idle_t *>(std::calloc(1, sizeof(uv_idle_t)));
    if (!idle) {
        return false;
    }
    handle_ = reinterpret_cast<uv_handle_t *>(idle);
    handle_->data = this;

    if (int err = uv_idle_init(loop, idle); err < 0) {
        std::free(idle);
        handle_ = nullptr;
        return false;
    }

    if (int err = uv_idle_start(idle, &UVSourceDefer::idleCb); err < 0) {
        cleanup();
        return false;
    }

    return true;
}

void UVSourceDefer::reset() {
    cleanup();
    if (!setup(loop_->nativeHandle())) {
        enabled_.store(false);
    }
}

void UVSourceDefer::setEnabled(bool enabled) {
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

void UVSourceDefer::idleCb(uv_idle_t *handle) {
    auto *self = static_cast<UVSourceDefer *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    bool keep = true;
    if (self->callback_) {
        keep = self->callback_();
    }
    if (!keep) {
        self->setEnabled(false);
    }
}

} // namespace uvloop

