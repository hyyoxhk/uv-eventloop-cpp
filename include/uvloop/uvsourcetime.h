#pragma once

#include <cstdint>
#include <memory>

#include <uv.h>

#include "uvloop/eventsourcetime.h"
#include "uvloop/uvsourcebase.h"

namespace uvloop {

class UVSourceTime final : public EventSourceTime, private UVSourceBase {
public:
    UVSourceTime(std::shared_ptr<UVLoop> loop, TimeCallback callback);
    ~UVSourceTime() override;

    uint64_t timeoutMs() const override { return timeoutMs_; }
    void setTimeoutMs(uint64_t timeoutMs) override;

    uint64_t repeatMs() const override { return repeatMs_; }
    void setRepeatMs(uint64_t repeatMs) override;

    void setEnabled(bool enabled) override;

private:
    static void timerCb(uv_timer_t *handle);
    bool setup(uv_loop_t *loop);
    void reset();

    uint64_t timeoutMs_ = 0;
    uint64_t repeatMs_ = 0;
    TimeCallback callback_;
};

} // namespace uvloop

