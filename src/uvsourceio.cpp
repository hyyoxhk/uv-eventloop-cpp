#include "uvloop/uvsourceio.h"

#include "uvloop/ioeventflag.h"
#include "uvloop/uvloop.h"

#include <cstdlib>

namespace uvloop {

static int ioFlagsToUv(int flags) {
    int result = 0;
    if (flags & IOEventFlagIn) {
        result |= UV_READABLE;
    }
    if (flags & IOEventFlagOut) {
        result |= UV_WRITABLE;
    }
    if (flags & IOEventFlagHup) {
        result |= UV_DISCONNECT;
    }
    return result;
}

static int uvToIoFlags(int uvEvents, int status) {
    int flags = 0;
    if (uvEvents & UV_READABLE) {
        flags |= IOEventFlagIn;
    }
    if (uvEvents & UV_WRITABLE) {
        flags |= IOEventFlagOut;
    }
    if (uvEvents & UV_DISCONNECT) {
        flags |= IOEventFlagHup;
    }
    if (status < 0) {
        flags |= IOEventFlagErr;
    }
    return flags;
}

UVSourceIO::UVSourceIO(std::shared_ptr<UVLoop> loop, int fd, int flags,
                       IOCallback callback)
    : EventSourceIO(std::move(loop)), m_fd(fd), m_flags(flags),
      m_callback(std::move(callback)) {
    setEnabled(true);
}

UVSourceIO::~UVSourceIO() = default;

void UVSourceIO::setFd(int fd) {
    if (m_fd == fd) {
        return;
    }
    m_fd = fd;
    if (isEnabled()) {
        reset();
    }
}

void UVSourceIO::setEvents(int flags) {
    if (m_flags == flags) {
        return;
    }
    m_flags = flags;
    if (isEnabled()) {
        reset();
    }
}

bool UVSourceIO::setup(uv_loop_t *loop) {
    auto *poll = static_cast<uv_poll_t *>(std::calloc(1, sizeof(uv_poll_t)));
    if (!poll) {
        return false;
    }
    m_handle = reinterpret_cast<uv_handle_t *>(poll);
    m_handle->data = this;

    if (int err = uv_poll_init(loop, poll, m_fd); err < 0) {
        std::free(poll);
        m_handle = nullptr;
        return false;
    }

    const int uvFlags = ioFlagsToUv(m_flags);
    if (int err = uv_poll_start(poll, uvFlags, &UVSourceIO::pollCb); err < 0) {
        // poll is initialized, can close.
        cleanup();
        return false;
    }

    return true;
}

void UVSourceIO::reset() {
    cleanup();
    if (!setup(m_loop->nativeHandle())) {
        m_enabled.store(false);
    }
}

void UVSourceIO::setEnabled(bool enabled) {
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

void UVSourceIO::pollCb(uv_poll_t *handle, int status, int events) {
    auto *self = static_cast<UVSourceIO *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    self->m_revents = uvToIoFlags(events, status);
    if (self->m_callback) {
        self->m_callback(self->m_fd, self->m_revents);
    }
}

} // namespace uvloop

