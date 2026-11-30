// I_WebControlAPI — REST komande + SSE događaji za Web UI, i statički fajlovi Web UI-ja
// (127.0.0.1:8090; interfaces.md Sek. 4; TR-SW-24).
#pragma once
#include <httplib.h>

#include "mw/event_bus.h"
#include "mw/receiver.h"
#include "util/config.h"

namespace o03 {

class WebControlApi {
 public:
  WebControlApi(const Config& config, Receiver& receiver, EventBus& events);
  void registerRoutes(httplib::Server& server);

 private:
  const Config& config_;
  Receiver& receiver_;
  EventBus& events_;
};

}  // namespace o03
