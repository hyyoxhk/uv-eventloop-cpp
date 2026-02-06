#pragma once

#include <memory>

#include <uv.h>

#include "uvloop/eventsourceio.h"
#include "uvloop/ioeventflag.h"
#include "uvloop/uvsourcebase.h"

namespace uvloop {

class UVSourceIO final : public EventSourceIO, private UVSourceBase {
public:
    UVSourceIO(std::shared_ptr<UVLoop> loop, int fd, int flags, IOCallback callback);
    ~UVSourceIO() override;

    int fd() const override { return fd_; }
    void setFd(int fd) override;

    int events() const override { return flags_; }
    void setEvents(int flags) override;

    int revents() const override { return revents_; }

    void setEnabled(bool enabled) override;

private:
    static void pollCb(uv_poll_t *handle, int status, int events);
    bool setup(uv_loop_t *loop);
    void reset();

    int fd_;
    int flags_;
    int revents_ = 0;
    IOCallback callback_;
};

} // namespace uvloop

