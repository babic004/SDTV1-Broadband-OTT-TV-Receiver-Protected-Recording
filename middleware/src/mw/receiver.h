// Receiver — orkestrator slučajeva upotrebe (UC-01..UC-08). Povezuje module middleware-a;
// HTTP sloj (api/) samo prevodi zahteve u pozive ove klase.
#pragma once
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

#include "mw/epg_control.h"
#include "mw/event_bus.h"
#include "mw/live_receiver.h"
#include "mw/ott_client.h"
#include "mw/pvr_control.h"
#include "mw/reminder.h"
#include "mw/service_control.h"
#include "mw/setup.h"
#include "pal/storage_pal.h"
#include "util/config.h"

namespace o03 {

class Receiver {
 public:
  Receiver(const Config& config, Setup& setup, OttClient& ott, ServiceControl& services, EpgControl& epg,
           LiveReceiver& live, PvrControl& pvr, Reminder& reminder, StoragePal& storage, EventBus& events);

  void restoreSession();   // pri pokretanju: sačuvan token → automatska prijava (REQ-02)

  // ---- UC-01 / UC-08: sesija
  nlohmann::json session();
  OpResult login(const std::string& username, const std::string& password);
  OpResult logout();   // aktivno snimanje se zaustavlja i čuva pod podrazumevanim nazivom
  std::string currentUser() const;

  // ---- UC-02 / UC-03: kanali, zap, EPG
  nlohmann::json channels();
  OpResult refreshChannels();
  OpResult zap(int64_t requestId, const std::string& channelId);
  nlohmann::json epg(const std::string& channelId) const;
  nlohmann::json status() const;

  // ---- UC-04: snimanje
  OpResult recordStart();
  OpResult recordPause();
  OpResult recordResume();
  OpResult recordStop();
  OpResult recordSave(const std::string& recordingId, const std::string& name, const std::string& location);

  // ---- UC-06 / UC-07: snimci
  nlohmann::json recordings() const;
  OpResult play(const std::string& recordingId);
  OpResult copyAsync(int64_t requestId, const std::string& recordingId, const std::string& name,
                     const std::string& location);
  OpResult cutAsync(int64_t requestId, const std::string& recordingId, const std::string& side, double seconds);
  OpResult remove(const std::string& recordingId);

  // ---- UC-08: podešavanja
  nlohmann::json settings() const;
  void applyQualitySetting(const nlohmann::json& settings);
  nlohmann::json updateSettings(const nlohmann::json& changes);
  nlohmann::json storageStats() const;

  // ---- UC-05: zakazivanje
  OpResult scheduleAdd(const nlohmann::json& body);
  nlohmann::json scheduleList() const;
  OpResult scheduleCancel(const std::string& id);
  OpResult scheduleDecide(const std::string& id, const std::string& action);
  OpResult scheduleExtend(const std::string& id, const std::string& end);

 private:
  enum class ChannelSource { Online, Cache, None, Unauthorized };
  ChannelSource loadChannels();
  bool startScheduled(const ScheduleItem& item);
  void stopScheduled(const ScheduleItem& item);
  OpResult requireLogin() const;

  const Config& config_;
  Setup& setup_;
  OttClient& ott_;
  ServiceControl& services_;
  EpgControl& epg_;
  LiveReceiver& live_;
  PvrControl& pvr_;
  Reminder& reminder_;
  StoragePal& storage_;
  EventBus& events_;

  mutable std::mutex mutex_;
  std::string user_;
  bool online_ = false;
  bool sessionInvalid_ = false;
  std::string scheduledRecordingId_;   // snimak koji je pokrenuo zakazani termin (kraj termina zaustavlja samo njega)
};

}  // namespace o03
