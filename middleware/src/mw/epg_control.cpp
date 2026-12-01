#include "mw/epg_control.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "util/log.h"

namespace o03 {

using nlohmann::json;

namespace {

// "2026-12-03T10:15:00+01:00" → Unix vreme (zona se uzima u obzir).
std::time_t parseIso(const std::string& text) {
  std::tm tm{};
  std::istringstream in(text.substr(0, 19));
  in >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
  std::time_t utc = timegm(&tm);
  if (text.size() >= 25) {
    int sign = text[19] == '-' ? -1 : 1;
    int hours = std::stoi(text.substr(20, 2)), minutes = std::stoi(text.substr(23, 2));
    utc -= sign * (hours * 3600 + minutes * 60);
  }
  return utc;
}

}  // namespace

EpgControl::EpgControl(OttClient& ott, int refreshMinutes) : ott_(ott), refreshMinutes_(refreshMinutes) {}

EpgControl::~EpgControl() { stop(); }

void EpgControl::start() {
  if (running_.exchange(true)) {
    refreshNow();
    return;
  }
  thread_ = std::thread(&EpgControl::run, this);
}

void EpgControl::stop() {
  if (!running_.exchange(false)) return;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    wakeUp_ = true;
  }
  cv_.notify_all();
  if (thread_.joinable()) thread_.join();
}

void EpgControl::refreshNow() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    wakeUp_ = true;
  }
  cv_.notify_all();
}

void EpgControl::run() {
  while (running_) {
    json fresh;
    auto status = ott_.epg(fresh);
    bool ok = status == OttStatus::Ok;
    if (ok) {
      std::lock_guard<std::mutex> lock(mutex_);
      epg_ = fresh;
      haveEpg_ = true;
      LOG_INFO("EPG", "EPG preuzet (" << fresh["channels"].size() << " kanala, 24 h)");
    } else {
      LOG_WARN("EPG", "preuzimanje EPG-a nije uspelo — zadržava se poslednji preuzet");
    }
    std::unique_lock<std::mutex> lock(mutex_);
    auto wait = ok ? std::chrono::minutes(refreshMinutes_) : std::chrono::minutes(1);   // Q-39
    cv_.wait_for(lock, wait, [this] { return wakeUp_ || !running_; });
    wakeUp_ = false;
  }
}

json EpgControl::query(const std::string& channelId) const {
  std::lock_guard<std::mutex> lock(mutex_);
  json result = {{"channel_id", channelId}, {"available", false}, {"now", nullptr}, {"next", nullptr},
                 {"events", json::array()}};
  if (!haveEpg_) return result;
  std::time_t now = std::time(nullptr);
  for (const auto& channel : epg_["channels"]) {
    if (channel["channel_id"] != channelId) continue;
    result["events"] = channel["events"];
    const auto& events = channel["events"];
    for (size_t i = 0; i < events.size(); ++i) {
      auto start = parseIso(events[i]["start"]), end = parseIso(events[i]["end"]);
      if (now >= start && now < end) {
        result["now"] = events[i];
        if (i + 1 < events.size()) result["next"] = events[i + 1];
        break;
      }
    }
    // Zastareo keš: nema emisije za trenutno vreme → "nedostupno" (Q-40).
    result["available"] = !result["now"].is_null();
  }
  return result;
}

}  // namespace o03
