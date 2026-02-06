#include "uvloop/uvsourceio.h"

#include "uvloop/uvloop.h"

#include <cstdlib>
#include <stdexcept>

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
    : EventSourceIO(std::move(loop)), fd_(fd), flags_(flags),
      callback_(std::move(callback)) {
    setEnabled(true);
}

UVSourceIO::~UVSourceIO() = default;

void UVSourceIO::setFd(int fd) {
    if (fd_ == fd) {
        return;
    }
    fd_ = fd;
    if (isEnabled()) {
        reset();
    }
}

void UVSourceIO::setEvents(int flags) {
    if (flags_ == flags) {
        return;
    }
    flags_ = flags;
    if (isEnabled()) {
        reset();
    }
}

bool UVSourceIO::setup(uv_loop_t *loop) {
    auto *poll = static_cast<uv_poll_t *>(std::calloc(1, sizeof(uv_poll_t)));
    if (!poll) {
        return false;
    }
    handle_ = reinterpret_cast<uv_handle_t *>(poll);
    handle_->data = this;

    if (int err = uv_poll_init(loop, poll, fd_); err < 0) {
        std::free(poll);
        handle_ = nullptr;
        return false;
    }

    const int uvFlags = ioFlagsToUv(flags_);
    if (int err = uv_poll_start(poll, uvFlags, &UVSourceIO::pollCb); err < 0) {
        // poll is initialized, can close.
        cleanup();
        return false;
    }

    return true;
}

void UVSourceIO::reset() {
    cleanup();
    if (!setup(loop_->nativeHandle())) {
        enabled_.store(false);
    }
}

void UVSourceIO::setEnabled(bool enabled) {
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

void UVSourceIO::pollCb(uv_poll_t *handle, int status, int events) {
    auto *self = static_cast<UVSourceIO *>(handle->data);
    if (!self || !self->isEnabled()) {
        return;
    }

    self->revents_ = uvToIoFlags(events, status);
    if (self->callback_) {
        self->callback_(self->fd_, self->revents_);
    }
}

} // namespace uvloop

