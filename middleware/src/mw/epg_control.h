// EPG Control + Event Info Cache (TR-SW-09): preuzimanje pri pokretanju i na 30 min, ponovni pokušaj
// na 60 s posle greške (Q-39); pri neuspehu ostaje poslednji preuzet EPG (Q-15/OQ-15).
#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <nlohmann/json.hpp>
#include <thread>

#include "mw/ott_client.h"

namespace o03 {

class EpgControl {
 public:
  EpgControl(OttClient& ott, int refreshMinutes);
  ~EpgControl();

  void start();          // posle uspešne prijave
  void stop();
  void refreshNow();     // probudi nit da odmah pokuša

  // { channel_id, available, now:{title,start,end}|null, next:{title,start}|null, events:[...] }
  nlohmann::json query(const std::string& channelId) const;

 private:
  void run();
  OttClient& ott_;
  int refreshMinutes_;
  mutable std::mutex mutex_;
  std::condition_variable cv_;
  std::thread thread_;
  std::atomic<bool> running_{false};
  bool wakeUp_ = false;
  nlohmann::json epg_;     // poslednji uspešno preuzet
  bool haveEpg_ = false;
};

}  // namespace o03
