#include "uvloop/uvsourceexit.h"

namespace uvloop {

UVSourceExit::UVSourceExit(std::shared_ptr<UVLoop> loop, EventCallback callback)
    : EventSource(std::move(loop)), callback_(std::move(callback)) {
    enabled_.store(true);
}

UVSourceExit::~UVSourceExit() = default;

void UVSourceExit::trigger() {
    if (!isEnabled()) {
        return;
    }
    enabled_.store(false);
    if (callback_) {
        callback_();
    }
}

} // namespace uvloop

