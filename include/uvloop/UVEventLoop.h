#pragma once

#include <memory>
#include <vector>

#include "uvloop/EventSource.h"
#include "uvloop/EventSourceAsync.h"
#include "uvloop/EventSourceIO.h"
#include "uvloop/EventSourceTime.h"

namespace uvloop {

class UVLoop;
class UVSourceExit;

class UVEventLoop {
public:
    UVEventLoop();

    bool exec();
    void exit();

    std::shared_ptr<EventSourceIO> addIOEvent(int fd, int flags, IOCallback callback);
    std::shared_ptr<EventSourceTime> addTimeEvent(TimeCallback callback);
    std::shared_ptr<EventSource> addExitEvent(EventCallback callback);
    std::shared_ptr<EventSource> addDeferEvent(TimeCallback callback);
    std::shared_ptr<EventSource> addPostEvent(EventCallback callback);
    std::shared_ptr<EventSourceAsync> addAsyncEvent(EventCallback callback);

private:
    std::shared_ptr<UVLoop> m_loop;
    std::vector<std::weak_ptr<UVSourceExit>> m_exitEvents;
};

} // namespace uvloop

