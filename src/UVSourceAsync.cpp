#include "uvloop/UVSourceAsync.h"

#include "uvloop/UVLoop.h"

#include <cstdlib>

namespace uvloop {

UVSourceAsync::UVSourceAsync(std::shared_ptr<UVLoop> loop, EventCallback callback)
    : EventSourceAsync(std::move(loop)), m_callback(std::move(callback)) {
    setEnabled(true);
}

UVSourceAsync::~UVSourceAsync() = default;

bool UVSourceAsync::setup(uv_loop_t *loop) {
    auto *async = static_cast<uv_async_t *>(std::calloc(1, sizeof(uv_async_t)));
    if (!async) {
        return false;
    }

    m_handle = reinterpret_cast<uv_handle_t *>(async);
    m_handle->data = this;

    if (int err = uv_async_init(loop, async, &UVSourceAsync::asyncCb); err < 0) {
        std::free(async);
        m_handle = nullptr;
        return false;
    }
    return true;
}

void UVSourceAsync::setEnabled(bool enabled) {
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

void UVSourceAsync::send() {
    if (!isEnabled() || !m_handle) {
        return;
    }
    uv_async_send(reinterpret_cast<uv_async_t *>(m_handle));
}

void UVSourceAsync::asyncCb(uv_async_t *handle) {
    auto *self = static_cast<UVSourceAsync *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }
    if (self->m_callback) {
        self->m_callback();
    }
}

} // namespace uvloop

