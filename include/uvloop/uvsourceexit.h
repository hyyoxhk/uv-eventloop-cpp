#pragma once

#include <utility>

#include "uvloop/eventsource.h"

namespace uvloop {

class UVSourceExit final : public EventSource {
public:
    UVSourceExit(std::shared_ptr<UVLoop> loop, EventCallback callback);
    ~UVSourceExit() override;

    void setEnabled(bool enabled) override { enabled_.store(enabled); }

    void trigger();

private:
    EventCallback callback_;
};

} // namespace uvloop

