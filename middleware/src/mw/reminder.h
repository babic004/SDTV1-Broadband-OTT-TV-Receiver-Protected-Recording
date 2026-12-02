// Reminder / Scheduler — zakazano snimanje (TR-SW-28, REQ-43..47, REQ-50, SEQ-6). Proširenje.
#pragma once
#include <atomic>
#include <ctime>
#include <functional>
#include <mutex>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>
#include <vector>

#include "mw/event_bus.h"
#include "mw/pvr_control.h"
#include "mw/service_control.h"
#include "pal/storage_pal.h"
#include "util/config.h"

namespace o03 {

struct ScheduleItem {
  std::string id, owner, channelId, channelName, name, location;
  std::time_t start = 0, end = 0;
  std::string state = "scheduled";   // scheduled | recording | done | missed | cancelled
  bool reminded = false;
  bool endReminded = false;          // upozorenje 60 s pre kraja je poslato (REQ-50)
  bool missedNotified = false;
};

class Reminder {
 public:
  using StartFn = std::function<bool(const ScheduleItem&)>;
  using StopFn = std::function<void(const ScheduleItem&)>;
  using UserFn = std::function<std::string()>;
  using ActiveFn = std::function<bool(const ScheduleItem&)>;   // da li zakazani snimak još traje

  Reminder(const Config& config, StoragePal& storage, EventBus& events);
  ~Reminder();

  void setCallbacks(StartFn start, StopFn stop, UserFn currentUser, ActiveFn isActive = nullptr);
  void startThread();

  // start/end: "YYYY-MM-DDTHH:MM" po lokalnom vremenu
  OpResult add(const std::string& owner, const ChannelInfo& channel, const std::string& start, const std::string& end,
               const std::string& name, const std::string& location);
  nlohmann::json list(const std::string& owner) const;
  OpResult cancel(const std::string& id, const std::string& owner);
  OpResult decide(const std::string& id, const std::string& owner, const std::string& action);   // switch | cancel
  // Produženje termina koji se upravo snima (REQ-50): end = "YYYY-MM-DDTHH:MM", mora biti posle sadašnjeg kraja.
  OpResult extend(const std::string& id, const std::string& owner, const std::string& end);
  nlohmann::json takeMissed(const std::string& owner);   // propušteni termini za obaveštenje pri prijavi

 private:
  void run();
  void load();
  void save() const;
  static nlohmann::json toJson(const ScheduleItem& item);

  const Config& config_;
  StoragePal& storage_;
  EventBus& events_;
  StartFn startFn_;
  StopFn stopFn_;
  UserFn userFn_;
  ActiveFn activeFn_;
  mutable std::mutex mutex_;
  std::vector<ScheduleItem> items_;
  std::atomic<bool> running_{false};
  std::thread thread_;
};

}  // namespace o03
