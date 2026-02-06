#include "uvloop/eventsource.h"

namespace uvloop {

EventSource::EventSource(std::shared_ptr<UVLoop> loop) : loop_(std::move(loop)) {}

EventSource::~EventSource() = default;

} // namespace uvloop

