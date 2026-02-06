#pragma once

#include <memory>

#include <uv.h>

#include "uvloop/EventSourceIO.h"
#include "uvloop/UVSourceBase.h"

namespace uvloop {

class UVSourceIO final : public EventSourceIO, private UVSourceBase {
public:
    UVSourceIO(std::shared_ptr<UVLoop> loop, int fd, int flags, IOCallback callback);
    ~UVSourceIO() override;

    int fd() const override { return m_fd; }
    void setFd(int fd) override;

    int events() const override { return m_flags; }
    void setEvents(int flags) override;

    int revents() const override { return m_revents; }

    void setEnabled(bool enabled) override;

private:
    static void pollCb(uv_poll_t *handle, int status, int events);
    bool setup(uv_loop_t *loop);
    void reset();

    int m_fd;
    int m_flags;
    int m_revents = 0;
    IOCallback m_callback;
};

} // namespace uvloop

