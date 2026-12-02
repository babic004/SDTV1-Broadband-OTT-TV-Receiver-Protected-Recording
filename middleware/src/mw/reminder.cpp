#include "mw/reminder.h"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>

#include "util/files.h"
#include "util/log.h"

namespace o03 {

using nlohmann::json;

namespace {

// "2026-12-03T10:15" (lokalno vreme) → time_t; 0 ako format nije ispravan.
std::time_t parseLocal(const std::string& text) {
  std::tm tm{};
  std::istringstream in(text);
  in >> std::get_time(&tm, "%Y-%m-%dT%H:%M");
  if (in.fail()) return 0;
  tm.tm_isdst = -1;
  return std::mktime(&tm);
}

std::string formatLocal(std::time_t t) {
  std::tm local{};
  localtime_r(&t, &local);
  std::ostringstream out;
  out << std::put_time(&local, "%Y-%m-%dT%H:%M");
  return out.str();
}

}  // namespace

Reminder::Reminder(const Config& config, StoragePal& storage, EventBus& events)
    : config_(config), storage_(storage), events_(events) {
  load();
}

Reminder::~Reminder() {
  running_ = false;
  if (thread_.joinable()) thread_.join();
}

void Reminder::setCallbacks(StartFn start, StopFn stop, UserFn currentUser, ActiveFn isActive) {
  startFn_ = std::move(start);
  stopFn_ = std::move(stop);
  userFn_ = std::move(currentUser);
  activeFn_ = std::move(isActive);
}

void Reminder::startThread() {
  running_ = true;
  thread_ = std::thread(&Reminder::run, this);
}

json Reminder::toJson(const ScheduleItem& i) {
  return {{"schedule_id", i.id}, {"owner", i.owner}, {"channel_id", i.channelId}, {"channel_name", i.channelName},
          {"start", formatLocal(i.start)}, {"end", formatLocal(i.end)}, {"name", i.name}, {"location", i.location},
          {"state", i.state}, {"reminded", i.reminded}, {"end_reminded", i.endReminded},
          {"missed_notified", i.missedNotified}};
}

void Reminder::load() {
  auto text = files::readFile(config_.scheduleFile);
  if (!text) return;
  try {
    for (const auto& j : json::parse(*text)) {
      ScheduleItem i;
      i.id = j["schedule_id"];
      i.owner = j["owner"];
      i.channelId = j["channel_id"];
      i.channelName = j.value("channel_name", "");
      i.start = parseLocal(j["start"]);
      i.end = parseLocal(j["end"]);
      i.name = j.value("name", "");
      i.location = j.value("location", "recordings");
      i.state = j.value("state", "scheduled");
      i.reminded = j.value("reminded", false);
      i.endReminded = j.value("end_reminded", false);
      i.missedNotified = j.value("missed_notified", false);
      items_.push_back(i);
    }
  } catch (...) {
    LOG_WARN("REMINDER", "schedule.json nije ispravan — ignoriše se");
  }
}

void Reminder::save() const {
  json out = json::array();
  for (const auto& i : items_) out.push_back(toJson(i));
  files::atomicWrite(config_.scheduleFile, out.dump(2));
}

OpResult Reminder::add(const std::string& owner, const ChannelInfo& channel, const std::string& start,
                       const std::string& end, const std::string& name, const std::string& location) {
  std::time_t s = parseLocal(start), e = parseLocal(end), now = std::time(nullptr);
  auto invalid = [](const std::string& reason) {
    OpResult r = OpResult::error(400, "SCHEDULE_INVALID", reason);
    r.data = {{"reason", reason}};
    return r;
  };
  // Pet pravila validacije (REQ-43).
  if (!s || !e) return invalid("Neispravan format datuma ili vremena");
  if (s <= now) return invalid("Početak mora biti u budućnosti");
  if (e <= s) return invalid("Kraj mora biti posle početka");
  auto dir = storage_.resolveInternalPath(location.empty() ? "recordings" : location);
  if (!dir) return invalid("Lokacija mora biti na internom skladištu uređaja");
  if (storage_.freeMegabytes(*dir) < config_.minFreeMb) return invalid("Nema dovoljno prostora (najmanje 500 MB)");
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& i : items_) {
    if (i.state == "scheduled" && s < i.end && i.start < e)
      return invalid("Termin se preklapa sa postojećim zakazanim snimanjem.");
  }
  ScheduleItem item;
  item.id = "sch-" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                                        std::chrono::system_clock::now().time_since_epoch()).count());
  item.owner = owner;
  item.channelId = channel.channelId;
  item.channelName = channel.name;
  item.start = s;
  item.end = e;
  item.name = name;
  item.location = location.empty() ? "recordings" : location;
  items_.push_back(item);
  save();
  LOG_INFO("REMINDER", "zakazano: " << item.channelName << " " << start << " – " << end);
  OpResult r = OpResult::ok(toJson(item));
  r.status = 201;
  return r;
}

json Reminder::list(const std::string& owner) const {
  std::lock_guard<std::mutex> lock(mutex_);
  json out = json::array();
  for (const auto& i : items_)
    if (i.owner == owner && (i.state == "scheduled" || i.state == "recording")) out.push_back(toJson(i));
  return out;
}

OpResult Reminder::cancel(const std::string& id, const std::string& owner) {
  std::lock_guard<std::mutex> lock(mutex_);
  for (auto& i : items_) {
    if (i.id == id && i.owner == owner && i.state == "scheduled") {
      i.state = "cancelled";
      save();
      return OpResult::ok();
    }
  }
  return OpResult::error(404, "NOT_FOUND", "Termin ne postoji");
}

OpResult Reminder::decide(const std::string& id, const std::string& owner, const std::string& action) {
  if (action == "cancel") return cancel(id, owner);
  ScheduleItem copy;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = std::find_if(items_.begin(), items_.end(), [&](const auto& i) { return i.id == id && i.owner == owner; });
    if (it == items_.end() || it->state != "scheduled") return OpResult::error(404, "NOT_FOUND", "Termin ne postoji");
    it->state = "recording";       // "Pređi": odmah prelazak i snimanje (REQ-46)
    copy = *it;
    save();
  }
  if (startFn_) startFn_(copy);
  return OpResult::ok();
}

OpResult Reminder::extend(const std::string& id, const std::string& owner, const std::string& end) {
  std::time_t e = parseLocal(end), now = std::time(nullptr);
  auto invalid = [](int status, const std::string& code, const std::string& reason) {
    OpResult r = OpResult::error(status, code, reason);
    r.data = {{"reason", reason}};
    return r;
  };
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = std::find_if(items_.begin(), items_.end(), [&](const auto& i) { return i.id == id && i.owner == owner; });
  if (it == items_.end()) return invalid(404, "NOT_FOUND", "Termin ne postoji");
  if (it->state != "recording") return invalid(409, "NOT_RECORDING", "Zakazano snimanje je već završeno");
  if (!e) return invalid(400, "SCHEDULE_INVALID", "Neispravan format vremena");
  if (e <= it->end || e <= now) return invalid(400, "SCHEDULE_INVALID", "Novo vreme kraja mora biti posle sadašnjeg kraja");
  for (const auto& i : items_) {                       // isto pravilo kao pri zakazivanju (REQ-43)
    if (&i != &*it && i.state == "scheduled" && it->start < i.end && i.start < e)
      return invalid(400, "SCHEDULE_INVALID", "Termin se preklapa sa postojećim zakazanim snimanjem.");
  }
  LOG_INFO("REMINDER", "produženo: " << it->channelName << " do " << end << " (bilo " << formatLocal(it->end) << ")");
  it->end = e;
  it->endReminded = false;                             // novo upozorenje 60 s pre novog kraja
  save();
  return OpResult::ok(toJson(*it));
}

json Reminder::takeMissed(const std::string& owner) {
  std::lock_guard<std::mutex> lock(mutex_);
  json out = json::array();
  for (auto& i : items_) {
    if (i.owner == owner && i.state == "missed" && !i.missedNotified) {
      out.push_back({{"name", i.name}, {"channel", i.channelName}, {"start", formatLocal(i.start)},
                     {"message", "Propušteno zakazano snimanje: " + i.name + ", " + i.channelName + ", " +
                                     formatLocal(i.start) + "."}});
      i.missedNotified = true;
    }
  }
  if (!out.empty()) save();
  return out;
}

void Reminder::run() {
  // Pri pokretanju: termini koji su prošli dok je uređaj bio ugašen su propušteni (REQ-47).
  {
    std::lock_guard<std::mutex> lock(mutex_);
    std::time_t now = std::time(nullptr);
    bool changed = false;
    for (auto& i : items_) {
      if (i.state == "scheduled" && i.start <= now) {
        i.state = "missed";
        changed = true;
      }
    }
    if (changed) save();
  }
  while (running_) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::time_t now = std::time(nullptr);
    std::string user = userFn_ ? userFn_() : "";
    std::vector<ScheduleItem> toStart, toStop;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      bool changed = false;
      for (auto& i : items_) {
        if (i.state == "scheduled" && !i.reminded && now >= i.start - 60 && i.owner == user) {
          i.reminded = true;
          changed = true;
          events_.publish("SCHEDULE_REMINDER", {{"schedule_id", i.id}, {"channel_id", i.channelId},
                                                {"channel_name", i.channelName}, {"name", i.name},
                                                {"start", formatLocal(i.start)},
                                                {"seconds_left", std::max<long>(0, i.start - now)}});
        }
        if (i.state == "scheduled" && now >= i.start) {
          i.state = i.owner == user ? "recording" : "missed";   // vlasnik nije prijavljen → propušteno
          changed = true;
          if (i.state == "recording") toStart.push_back(i);
        }
        // 60 s pre kraja termina koji se snima: upozorenje sa mogućnošću produženja (REQ-50). Samo ako je
        // zakazani snimak i dalje aktivan (korisnik ga nije ručno zaustavio) i vlasnik je prijavljen.
        if (i.state == "recording" && !i.endReminded && now >= i.end - 60 && now < i.end && i.owner == user &&
            (!activeFn_ || activeFn_(i))) {
          i.endReminded = true;
          changed = true;
          events_.publish("SCHEDULE_END_REMINDER", {{"schedule_id", i.id}, {"channel_id", i.channelId},
                                                    {"channel_name", i.channelName}, {"name", i.name},
                                                    {"end", formatLocal(i.end)},
                                                    {"seconds_left", std::max<long>(0, i.end - now)}});
        }
        if (i.state == "recording" && now >= i.end) {
          i.state = "done";
          changed = true;
          toStop.push_back(i);
        }
      }
      if (changed) save();
    }
    for (const auto& i : toStart)
      if (startFn_) startFn_(i);
    for (const auto& i : toStop)
      if (stopFn_) stopFn_(i);
  }
}

}  // namespace o03
