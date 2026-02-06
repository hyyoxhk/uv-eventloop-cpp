#pragma once

#include <memory>

#include <uv.h>

#include "uvloop/EventSourceAsync.h"
#include "uvloop/UVSourceBase.h"

namespace uvloop {

class UVSourceAsync final : public EventSourceAsync, private UVSourceBase {
public:
    UVSourceAsync(std::shared_ptr<UVLoop> loop, EventCallback callback);
    ~UVSourceAsync() override;

    void setEnabled(bool enabled) override;
    void send() override;

private:
    static void asyncCb(uv_async_t *handle);
    bool setup(uv_loop_t *loop);

    EventCallback m_callback;
};

} // namespace uvloop

