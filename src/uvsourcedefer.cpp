#include "uvloop/uvsourcedefer.h"

#include "uvloop/uvloop.h"

#include <cstdlib>

namespace uvloop {

UVSourceDefer::UVSourceDefer(std::shared_ptr<UVLoop> loop, TimeCallback callback)
    : EventSource(std::move(loop)), m_callback(std::move(callback)) {
    setEnabled(true);
}

UVSourceDefer::~UVSourceDefer() = default;

bool UVSourceDefer::setup(uv_loop_t *loop) {
    auto *idle = static_cast<uv_idle_t *>(std::calloc(1, sizeof(uv_idle_t)));
    if (!idle) {
        return false;
    }
    m_handle = reinterpret_cast<uv_handle_t *>(idle);
    m_handle->data = this;

    if (int err = uv_idle_init(loop, idle); err < 0) {
        std::free(idle);
        m_handle = nullptr;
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
    if (!setup(m_loop->nativeHandle())) {
        m_enabled.store(false);
    }
}

void UVSourceDefer::setEnabled(bool enabled) {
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

void UVSourceDefer::idleCb(uv_idle_t *handle) {
    auto *self = static_cast<UVSourceDefer *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    bool keep = true;
    if (self->m_callback) {
        keep = self->m_callback();
    }
    if (!keep) {
        self->setEnabled(false);
    }
}

} // namespace uvloop

