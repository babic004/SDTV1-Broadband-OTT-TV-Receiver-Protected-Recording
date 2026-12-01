// I_LocalMediaStream — dešifrovani MPD i segmenti za Shaka Player (127.0.0.1:8091; TR-SW-08).
// Odvojen od komandnog API-ja (drugi port); CORS dozvoljava samo Web UI sa 8090.
#pragma once
#include <httplib.h>

#include "mw/live_receiver.h"
#include "mw/pvr_control.h"
#include "util/config.h"

namespace o03 {

class LocalMediaStream {
 public:
  LocalMediaStream(const Config& config, LiveReceiver& live, PvrControl& pvr);
  void registerRoutes(httplib::Server& server);

 private:
  const Config& config_;
  LiveReceiver& live_;
  PvrControl& pvr_;
};

}  // namespace o03
