#pragma once

#include <memory>

#include <uv.h>

#include "uvloop/EventSource.h"
#include "uvloop/UVSourceBase.h"

namespace uvloop {

class UVSourceDefer final : public EventSource, private UVSourceBase {
public:
    UVSourceDefer(std::shared_ptr<UVLoop> loop, TimeCallback callback);
    ~UVSourceDefer() override;

    void setEnabled(bool enabled) override;

private:
    static void idleCb(uv_idle_t *handle);
    bool setup(uv_loop_t *loop);
    void reset();

    TimeCallback m_callback;
};

} // namespace uvloop

