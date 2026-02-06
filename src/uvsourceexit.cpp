#include "uvloop/uvsourceexit.h"

namespace uvloop {

UVSourceExit::UVSourceExit(std::shared_ptr<UVLoop> loop, EventCallback callback)
    : EventSource(std::move(loop)), m_callback(std::move(callback)) {
    m_enabled.store(true);
}

UVSourceExit::~UVSourceExit() = default;

void UVSourceExit::trigger() {
    if (!isEnabled()) {
        return;
    }
    m_enabled.store(false);
    if (m_callback) {
        m_callback();
    }
}

} // namespace uvloop

