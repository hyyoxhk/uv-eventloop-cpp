#pragma once

#include <memory>

#include <uv.h>

#include "uvloop/eventsource.h"
#include "uvloop/uvsourcebase.h"

namespace uvloop {

class UVSourcePost final : public EventSource, private UVSourceBase {
public:
    UVSourcePost(std::shared_ptr<UVLoop> loop, EventCallback callback);
    ~UVSourcePost() override;

    void setEnabled(bool enabled) override;

    // Trigger once (thread-safe).
    void post();

private:
    static void asyncCb(uv_async_t *handle);
    bool setup(uv_loop_t *loop);

    EventCallback m_callback;
};

} // namespace uvloop

