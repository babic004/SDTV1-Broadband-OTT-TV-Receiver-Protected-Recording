#include "util/config.h"

#include <cstdlib>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace o03 {

namespace {

fs::path expandHome(const std::string& path) {
  if (!path.empty() && path[0] == '~') {
    const char* home = std::getenv("HOME");
    return fs::path(home ? home : "") / path.substr(path.size() > 1 && path[1] == '/' ? 2 : 1);
  }
  return fs::path(path);
}

}  // namespace

Config Config::load(const fs::path& configFile, const fs::path& repoRoot) {
  std::ifstream in(configFile);
  if (!in) throw std::runtime_error("ne postoji konfiguracioni fajl: " + configFile.string());
  nlohmann::json j = nlohmann::json::parse(in);

  Config c;
  c.headendUrl = j.value("headend_url", c.headendUrl);
  if (j.contains("listen")) {
    c.bind = j["listen"].value("bind", c.bind);
    c.apiPort = j["listen"].value("api_port", c.apiPort);
    c.mediaPort = j["listen"].value("media_port", c.mediaPort);
  }

  const auto& p = j.at("paths");
  c.dataRoot = expandHome(p.value("data_root", "~/.local/share/o03-receiver"));
  c.recordingsDir = c.dataRoot / p.value("recordings", "recordings");
  c.sysMemKeysDir = c.dataRoot / p.value("sys_mem_keys", "sys_mem/keys");
  c.sessionTokenFile = c.dataRoot / p.value("session_token", "state/session.token");
  c.settingsFile = c.dataRoot / p.value("settings", "state/settings.json");
  c.channelCacheFile = c.dataRoot / p.value("channel_cache", "state/channels_cache.json");
  c.scheduleFile = c.dataRoot / p.value("schedule", "state/schedule.json");
  c.logsDir = c.dataRoot / p.value("logs", "logs");

  if (j.contains("timing_ms")) {
    const auto& t = j["timing_ms"];
    c.httpTimeoutMs = t.value("http_timeout", c.httpTimeoutMs);
    c.signalLostAfterMs = t.value("signal_lost_after", c.signalLostAfterMs);
    c.signalRetryMs = t.value("signal_retry", c.signalRetryMs);
    c.wrongKeyRetryMs = t.value("wrong_key_retry", c.wrongKeyRetryMs);
  }
  if (j.contains("cache_min")) {
    c.epgRefreshMin = j["cache_min"].value("epg_refresh", c.epgRefreshMin);
    c.channelListTtlMin = j["cache_min"].value("channel_list_ttl", c.channelListTtlMin);
  }
  if (j.contains("storage")) {
    c.minFreeMb = j["storage"].value("min_free_mb", c.minFreeMb);
    c.warnFreeMinutes = j["storage"].value("warn_free_minutes", c.warnFreeMinutes);
  }
  c.debugLog = j.value("debug_log", false);

  c.webRoot = repoRoot / "web";
  c.signalLostDir = repoRoot / "assets" / "signal_lost";
  return c;
}

}  // namespace o03
