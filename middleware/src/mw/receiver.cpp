#include "mw/receiver.h"

#include <thread>

#include "util/log.h"

namespace o03 {

using nlohmann::json;

Receiver::Receiver(const Config& config, Setup& setup, OttClient& ott, ServiceControl& services, EpgControl& epg,
                   LiveReceiver& live, PvrControl& pvr, Reminder& reminder, StoragePal& storage, EventBus& events)
    : config_(config), setup_(setup), ott_(ott), services_(services), epg_(epg), live_(live), pvr_(pvr),
      reminder_(reminder), storage_(storage), events_(events) {
  reminder_.setCallbacks([this](const ScheduleItem& i) { return startScheduled(i); },
                         [this](const ScheduleItem& i) { stopScheduled(i); }, [this] { return currentUser(); },
                         [this](const ScheduleItem&) {
                           std::lock_guard<std::mutex> lock(mutex_);
                           return !scheduledRecordingId_.empty() && pvr_.activeRecordingId() == scheduledRecordingId_;
                         });
  applyQualitySetting(setup_.settings());
}

// Settings → Video → Kvalitet slike (REQ-40, Q-132): "auto" ili visina ("1080", "720", ...) = gornja granica ABR-a.
void Receiver::applyQualitySetting(const json& settings) {
  int height = 0;
  if (settings.contains("video") && settings["video"].is_object()) {
    std::string quality = settings["video"].value("quality", "auto");
    try {
      height = quality == "auto" ? 0 : std::stoi(quality);
    } catch (...) {
      height = 0;
    }
  }
  live_.setQualityCap(height);
}

std::string Receiver::currentUser() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return user_;
}

OpResult Receiver::requireLogin() const {
  if (currentUser().empty()) return OpResult::error(401, "NOT_LOGGED_IN", "Korisnik nije prijavljen");
  return OpResult::ok();
}

// Lista kanala: head-end, a bez mreže keš na disku koji važi 30 min (Q-38, Q-126).
Receiver::ChannelSource Receiver::loadChannels() {
  json channels;
  auto status = ott_.services(channels);
  std::lock_guard<std::mutex> lock(mutex_);
  if (status == OttStatus::Ok) {
    services_.setChannels(channels);
    setup_.saveChannelCache(channels);
    online_ = true;
    sessionInvalid_ = false;
    return ChannelSource::Online;
  }
  online_ = false;
  if (status == OttStatus::Unauthorized) {
    sessionInvalid_ = true;
    services_.setChannels(json::array());
    return ChannelSource::Unauthorized;
  }
  if (auto cached = setup_.loadChannelCache()) {
    services_.setChannels(*cached);
    return ChannelSource::Cache;
  }
  services_.setChannels(json::array());
  return ChannelSource::None;
}

void Receiver::restoreSession() {
  auto session = setup_.loadSession();
  if (!session) return;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    user_ = session->user;
  }
  ott_.setToken(session->token);
  auto source = loadChannels();
  LOG_INFO("RECEIVER", "sačuvana sesija za '" << session->user << "' — kanali: "
                                              << (source == ChannelSource::Online  ? "head-end"
                                                  : source == ChannelSource::Cache ? "keš (offline)"
                                                  : source == ChannelSource::Unauthorized ? "token odbijen"
                                                                                          : "nema"));
  if (source == ChannelSource::Online) epg_.start();
}

json Receiver::session() {
  std::string user = currentUser();
  if (user.empty()) return {{"logged_in", false}};
  // Ako smo bili offline, probaj ponovo (npr. mreža se vratila).
  bool wasOnline;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    wasOnline = online_;
  }
  if (!wasOnline) {
    if (loadChannels() == ChannelSource::Online) epg_.start();
  }
  std::lock_guard<std::mutex> lock(mutex_);
  return {{"logged_in", true},
          {"user", user_},
          {"online", online_},
          {"session_invalid", sessionInvalid_},
          {"channels", services_.channels().size()},
          {"missed_schedules", reminder_.takeMissed(user_)}};
}

OpResult Receiver::login(const std::string& username, const std::string& password) {
  if (username.empty() || password.empty())
    return OpResult::error(400, "EMPTY_FIELDS", "Unesite korisničko ime i lozinku");
  std::string token;
  auto status = ott_.login(username, password, token);
  if (status == OttStatus::InvalidCredentials)
    return OpResult::error(401, "INVALID_CREDENTIALS", "Pogrešni podaci, pokušajte ponovo");
  if (status != OttStatus::Ok) return OpResult::error(503, "NO_SIGNAL", "No Signal");
  setup_.saveSession({username, token});
  {
    std::lock_guard<std::mutex> lock(mutex_);
    user_ = username;
  }
  loadChannels();
  epg_.start();
  LOG_INFO("RECEIVER", "prijavljen korisnik " << username);
  return OpResult::ok({{"user", username}});
}

OpResult Receiver::logout() {
  if (pvr_.activeRecordingId()) pvr_.stop("logout");   // snimak ostaje sačuvan pod podrazumevanim nazivom
  live_.stop();
  setup_.deleteSession();   // briše SAMO token; tabele ključeva ostaju (TR-SW-04)
  ott_.setToken("");
  {
    std::lock_guard<std::mutex> lock(mutex_);
    LOG_INFO("RECEIVER", "odjava korisnika " << user_);
    user_.clear();
    online_ = false;
    sessionInvalid_ = false;
  }
  return OpResult::ok();
}

json Receiver::channels() {
  if (!currentUser().empty()) loadChannels();
  std::lock_guard<std::mutex> lock(mutex_);
  return {{"channels", services_.toJson()}, {"from_cache", !online_}};
}

OpResult Receiver::refreshChannels() {
  if (auto r = requireLogin(); r.status != 200) return r;
  auto source = loadChannels();
  if (source == ChannelSource::Online) epg_.refreshNow();
  json payload;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    payload = {{"channels", services_.toJson()}, {"from_cache", !online_}};
  }
  events_.publish("CHANNELS_UPDATED", payload);
  return OpResult::ok(payload);
}

OpResult Receiver::zap(int64_t requestId, const std::string& channelId) {
  if (auto r = requireLogin(); r.status != 200) return r;
  auto channel = services_.findById(channelId);
  if (!channel) return OpResult::error(404, "UNKNOWN_CHANNEL", "Kanal ne postoji");
  live_.zap(*channel, requestId);
  setup_.updateSettings({{"last_channel", channelId}});   // REQ-07
  OpResult r = OpResult::ok({{"request_id", requestId}, {"channel_id", channelId}});
  r.status = 202;
  return r;
}

json Receiver::epg(const std::string& channelId) const { return epg_.query(channelId); }

json Receiver::status() const {
  return {{"live", live_.status()}, {"recording", pvr_.status()}, {"user", currentUser()}};
}

// ---------------------------------------------------------------- snimanje
OpResult Receiver::recordStart() {
  if (auto r = requireLogin(); r.status != 200) return r;
  auto channelId = live_.currentChannelId();
  if (!channelId || !live_.hasSignal())
    return OpResult::error(409, "NO_SIGNAL", "Snimanje nije moguće bez signala");   // REQ-20
  auto channel = services_.findById(*channelId);
  if (!channel) return OpResult::error(404, "UNKNOWN_CHANNEL", "Kanal ne postoji");
  auto now = epg_.query(*channelId)["now"];
  std::string program = now.is_null() ? "Nepoznato" : now.value("title", "Nepoznato");
  std::string location = settings().value("default_location", "recordings");
  return pvr_.start(currentUser(), *channel, program, location);
}

OpResult Receiver::recordPause() { return pvr_.pause(); }
OpResult Receiver::recordResume() { return pvr_.resume(); }
OpResult Receiver::recordStop() { return pvr_.stop("user"); }

OpResult Receiver::recordSave(const std::string& recordingId, const std::string& name, const std::string& location) {
  return pvr_.save(recordingId, currentUser(), name, location);
}

// ---------------------------------------------------------------- snimci
json Receiver::recordings() const { return {{"recordings", pvr_.list(currentUser())}}; }

OpResult Receiver::play(const std::string& recordingId) {
  if (auto r = requireLogin(); r.status != 200) return r;
  return pvr_.openPlayback(recordingId, currentUser());
}

OpResult Receiver::copyAsync(int64_t requestId, const std::string& recordingId, const std::string& name,
                             const std::string& location) {
  std::string owner = currentUser();
  std::thread([=] {
    auto r = pvr_.copy(recordingId, owner, name, location);
    json data = {{"request_id", requestId}, {"op", "copy"}, {"recording_id", recordingId}};
    if (r.status == 200) {
      data.update(r.data);
      events_.publish("OP_DONE", data);
    } else {
      data["code"] = r.code;
      data["message"] = r.message;
      events_.publish("OP_FAILED", data);
    }
  }).detach();
  OpResult r = OpResult::ok({{"request_id", requestId}});
  r.status = 202;
  return r;
}

OpResult Receiver::cutAsync(int64_t requestId, const std::string& recordingId, const std::string& side,
                            double seconds) {
  // Validaciju radimo odmah (REQ-37), a samo izvršenje u pozadini.
  if (seconds <= 0) return OpResult::error(400, "INVALID_CUT", "Neispravno trajanje za skraćivanje");
  std::string owner = currentUser();
  std::thread([=] {
    auto r = pvr_.cut(recordingId, owner, side, seconds);
    json data = {{"request_id", requestId}, {"op", "cut"}, {"recording_id", recordingId}};
    if (r.status == 200) {
      data.update(r.data);
      events_.publish("OP_DONE", data);
    } else {
      data["code"] = r.code;
      data["message"] = r.message;
      events_.publish("OP_FAILED", data);
    }
  }).detach();
  OpResult r = OpResult::ok({{"request_id", requestId}});
  r.status = 202;
  return r;
}

OpResult Receiver::remove(const std::string& recordingId) { return pvr_.remove(recordingId, currentUser()); }

// ---------------------------------------------------------------- podešavanja
json Receiver::settings() const { return setup_.settings(); }

json Receiver::updateSettings(const json& changes) {
  if (changes.contains("default_location")) {
    auto loc = changes["default_location"].get<std::string>();
    if (!storage_.resolveInternalPath(loc)) {
      json error = {{"error", {{"code", "EXTERNAL_PATH"}, {"message", "Lokacija mora biti na internom skladištu"}}}};
      return error;
    }
  }
  json result = setup_.updateSettings(changes);
  if (changes.contains("video")) applyQualitySetting(result);
  return result;
}

json Receiver::storageStats() const { return pvr_.storageStats(currentUser()); }

// ---------------------------------------------------------------- zakazivanje
OpResult Receiver::scheduleAdd(const json& body) {
  if (auto r = requireLogin(); r.status != 200) return r;
  auto channel = services_.findById(body.value("channel_id", ""));
  if (!channel) return OpResult::error(400, "SCHEDULE_INVALID", "Nepoznat kanal");
  return reminder_.add(currentUser(), *channel, body.value("start", ""), body.value("end", ""), body.value("name", ""),
                       body.value("location", settings().value("default_location", "recordings")));
}

json Receiver::scheduleList() const { return {{"schedule", reminder_.list(currentUser())}}; }
OpResult Receiver::scheduleCancel(const std::string& id) { return reminder_.cancel(id, currentUser()); }
OpResult Receiver::scheduleDecide(const std::string& id, const std::string& action) {
  return reminder_.decide(id, currentUser(), action);
}
OpResult Receiver::scheduleExtend(const std::string& id, const std::string& end) {
  return reminder_.extend(id, currentUser(), end);
}

bool Receiver::startScheduled(const ScheduleItem& item) {
  auto channel = services_.findById(item.channelId);
  if (!channel) return false;
  if (pvr_.activeRecordingId()) pvr_.stop("schedule");   // sukob sa ručnim snimanjem (REQ-45)
  live_.zap(*channel, 0);                                // request_id 0 = sistemski zap
  setup_.updateSettings({{"last_channel", item.channelId}});
  auto now = epg_.query(item.channelId)["now"];
  auto r = pvr_.start(item.owner, *channel, now.is_null() ? "Nepoznato" : now.value("title", "Nepoznato"),
                      item.location, item.name.empty() ? "" : item.name);
  LOG_INFO("RECEIVER", "zakazano snimanje počelo: " << item.channelName << " → " << r.status);
  if (r.status != 200) return false;
  std::lock_guard<std::mutex> lock(mutex_);
  scheduledRecordingId_ = r.data.value("recording_id", "");
  return true;
}

void Receiver::stopScheduled(const ScheduleItem& item) {
  std::string scheduledId;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    scheduledId.swap(scheduledRecordingId_);
  }
  // Ako je korisnik u međuvremenu ručno zaustavio zakazani snimak i pokrenuo novi, novi se ne dira.
  if (pvr_.activeRecordingId() != scheduledId) {
    LOG_INFO("RECEIVER", "kraj termina " << item.channelName << ": zakazani snimak već zaustavljen");
    return;
  }
  pvr_.stop("schedule_end");
  LOG_INFO("RECEIVER", "zakazano snimanje završeno: " << item.channelName);
}

}  // namespace o03
