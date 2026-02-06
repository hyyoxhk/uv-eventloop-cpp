#pragma once

#include <atomic>
#include <functional>
#include <memory>

namespace uvloop {

class UVLoop;

class EventSource : public std::enable_shared_from_this<EventSource> {
public:
    virtual ~EventSource();

    EventSource(const EventSource &) = delete;
    EventSource &operator=(const EventSource &) = delete;

    bool isEnabled() const noexcept { return enabled_.load(); }

    // For most sources: enables/starts the underlying handle.
    virtual void setEnabled(bool enabled) = 0;

protected:
    explicit EventSource(std::shared_ptr<UVLoop> loop);

    std::shared_ptr<UVLoop> loop_;
    std::atomic<bool> enabled_{false};
};

using EventCallback = std::function<void()>;
using TimeCallback = std::function<bool()>; // return true to keep, false to stop
using IOCallback = std::function<void(int fd, int revents)>;

} // namespace uvloop

