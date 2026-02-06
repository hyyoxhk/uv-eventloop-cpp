#include "uvloop/eventsource.h"

namespace uvloop {

EventSource::EventSource(std::shared_ptr<UVLoop> loop)
    : m_loop(std::move(loop)) {}

EventSource::~EventSource() = default;

} // namespace uvloop

