#pragma once

#include "uvloop/eventsource.h"

namespace uvloop {

class UVSourceExit final : public EventSource {
public:
    UVSourceExit(std::shared_ptr<UVLoop> loop, EventCallback callback);
    ~UVSourceExit() override;

    void setEnabled(bool enabled) override { m_enabled.store(enabled); }

    void trigger();

private:
    EventCallback m_callback;
};

} // namespace uvloop

