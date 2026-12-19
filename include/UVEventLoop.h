#pragma once

#include <memory>
#include <vector>

#include "EventSource.h"
#include "EventSourceAsync.h"
#include "EventSourceIO.h"
#include "EventSourceTime.h"
#include "EventSourceTcpClient.h"
#include "EventSourceTcpServer.h"
#include "EventSourceUdpClient.h"
#include "EventSourceUdpServer.h"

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
    std::shared_ptr<EventSourceTcpServer> createTcpServer();
    std::shared_ptr<EventSourceTcpClient> createTcpClient();
    std::shared_ptr<EventSourceUdpServer> createUdpServer();
    std::shared_ptr<EventSourceUdpClient> createUdpClient();

private:
    std::shared_ptr<UVLoop> m_loop;
    std::vector<std::weak_ptr<UVSourceExit>> m_exitEvents;
};

} // namespace uvloop

