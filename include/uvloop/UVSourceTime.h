#pragma once

#include <cstdint>
#include <memory>

#include <uv.h>

#include "uvloop/EventSourceTime.h"
#include "uvloop/UVSourceBase.h"

namespace uvloop {

class UVSourceTime final : public EventSourceTime, private UVSourceBase {
public:
    UVSourceTime(std::shared_ptr<UVLoop> loop, TimeCallback callback);
    ~UVSourceTime() override;

    uint64_t timeoutMs() const override { return m_timeoutMs; }
    void setTimeoutMs(uint64_t timeoutMs) override;

    uint64_t repeatMs() const override { return m_repeatMs; }
    void setRepeatMs(uint64_t repeatMs) override;

    void setEnabled(bool enabled) override;

private:
    static void timerCb(uv_timer_t *handle);
    bool setup(uv_loop_t *loop);
    void reset();

    uint64_t m_timeoutMs = 0;
    uint64_t m_repeatMs = 0;
    TimeCallback m_callback;
};

} // namespace uvloop

