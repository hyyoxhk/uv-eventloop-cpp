#include "uvloop/UVSourcePost.h"

#include "uvloop/UVLoop.h"

#include <cstdlib>

namespace uvloop {

UVSourcePost::UVSourcePost(std::shared_ptr<UVLoop> loop, EventCallback callback)
    : EventSource(std::move(loop)), m_callback(std::move(callback)) {
    setEnabled(true);
    post();
}

UVSourcePost::~UVSourcePost() = default;

bool UVSourcePost::setup(uv_loop_t *loop) {
    auto *async = static_cast<uv_async_t *>(std::calloc(1, sizeof(uv_async_t)));
    if (!async) {
        return false;
    }
    m_handle = reinterpret_cast<uv_handle_t *>(async);
    m_handle->data = this;

    if (int err = uv_async_init(loop, async, &UVSourcePost::asyncCb); err < 0) {
        std::free(async);
        m_handle = nullptr;
        return false;
    }
    return true;
}

void UVSourcePost::setEnabled(bool enabled) {
    if (!enabled) {
        m_enabled.store(false);
        cleanup();
        return;
    }
    if (!isEnabled()) {
        m_enabled.store(true);
    }
    if (!m_handle && !setup(m_loop->nativeHandle())) {
        m_enabled.store(false);
    }
}

void UVSourcePost::post() {
    if (!isEnabled() || !m_handle) {
        return;
    }
    uv_async_send(reinterpret_cast<uv_async_t *>(m_handle));
}

void UVSourcePost::asyncCb(uv_async_t *handle) {
    auto *self = static_cast<UVSourcePost *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    // One-shot by default.
    self->m_enabled.store(false);
    if (self->m_callback) {
        self->m_callback();
    }
    self->cleanup();
}

} // namespace uvloop

