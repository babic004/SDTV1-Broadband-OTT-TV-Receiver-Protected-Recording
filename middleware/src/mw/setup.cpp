#include "mw/setup.h"

#include <chrono>

#include "util/files.h"
#include "util/log.h"

namespace o03 {

using nlohmann::json;

namespace {
int64_t nowSeconds() {
  return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}
}  // namespace

Setup::Setup(const Config& config) : config_(config) {}

std::optional<Session> Setup::loadSession() const {
  auto text = files::readFile(config_.sessionTokenFile);
  if (!text) return std::nullopt;
  try {
    auto j = json::parse(*text);
    return Session{j.at("user").get<std::string>(), j.at("token").get<std::string>()};
  } catch (...) {
    LOG_WARN("SETUP", "fajl sesije nije ispravan — tretira se kao nevažeći token");
    return Session{"", "invalid"};
  }
}

bool Setup::saveSession(const Session& session) {
  json j = {{"user", session.user}, {"token", session.token}};
  return files::atomicWrite(config_.sessionTokenFile, j.dump(), 0600);
}

void Setup::deleteSession() {
  std::error_code ec;
  std::filesystem::remove(config_.sessionTokenFile, ec);
}

json Setup::defaultSettings() {
  return {
      {"last_channel", ""},
      {"volume", 50},
      {"muted", false},
      {"video", {{"brightness", 100}, {"contrast", 100}, {"font_size", "srednji"}, {"quality", "auto"}}},   // Q-132
      {"audio", {{"profile", "stereo"}}},
      {"default_location", "recordings"},
  };
}

json Setup::settings() const {
  std::lock_guard<std::mutex> lock(mutex_);
  json result = defaultSettings();
  if (auto text = files::readFile(config_.settingsFile)) {
    try {
      result.merge_patch(json::parse(*text));
    } catch (...) {
      LOG_WARN("SETUP", "settings.json nije ispravan — koriste se podrazumevana podešavanja");
    }
  }
  return result;
}

json Setup::updateSettings(const json& changes) {
  json current = settings();
  current.merge_patch(changes);
  std::lock_guard<std::mutex> lock(mutex_);
  files::atomicWrite(config_.settingsFile, current.dump(2));
  return current;
}

void Setup::saveChannelCache(const json& channels) {
  json j = {{"saved_at", nowSeconds()}, {"channels", channels}};
  files::atomicWrite(config_.channelCacheFile, j.dump(2));
}

std::optional<json> Setup::loadChannelCache() const {
  auto text = files::readFile(config_.channelCacheFile);
  if (!text) return std::nullopt;
  try {
    auto j = json::parse(*text);
    int64_t age = nowSeconds() - j.at("saved_at").get<int64_t>();
    if (age > int64_t(config_.channelListTtlMin) * 60) return std::nullopt;   // istekao (Q-38, Q-126)
    return j.at("channels");
  } catch (...) {
    return std::nullopt;
  }
}

}  // namespace o03
