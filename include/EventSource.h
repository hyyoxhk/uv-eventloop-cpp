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

    bool isEnabled() const noexcept { return m_enabled.load(); }

    // For most sources: enables/starts the underlying handle.
    virtual void setEnabled(bool enabled) = 0;

protected:
    explicit EventSource(std::shared_ptr<UVLoop> loop);

    std::shared_ptr<UVLoop> m_loop;
    std::atomic<bool> m_enabled{false};
};

using EventCallback = std::function<void()>;
using TimeCallback = std::function<bool()>; // return true to keep, false to stop
using IOCallback = std::function<void(int fd, int revents)>;
using UdpErrorCallback = std::function<void(int status)>;

} // namespace uvloop

