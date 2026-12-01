// Setup — perzistencija sesije (token), podešavanja i keša liste kanala (TR-SW-01..04, Q-38, Q-87).
#pragma once
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

#include "util/config.h"

namespace o03 {

struct Session {
  std::string user;
  std::string token;
};

class Setup {
 public:
  explicit Setup(const Config& config);

  // ---- sesija: { "user": ..., "token": ... }, dozvole 0600
  std::optional<Session> loadSession() const;
  bool saveSession(const Session& session);
  void deleteSession();   // Log Out briše SAMO token (TR-SW-04)

  // ---- podešavanja (poslednji kanal, zvuk, video...)
  nlohmann::json settings() const;
  nlohmann::json updateSettings(const nlohmann::json& changes);   // spaja izmene i čuva

  // ---- keš liste kanala (važi channel_list_ttl minuta)
  void saveChannelCache(const nlohmann::json& channels);
  std::optional<nlohmann::json> loadChannelCache() const;   // nullopt ako ne postoji ili je istekao

 private:
  static nlohmann::json defaultSettings();
  const Config& config_;
  mutable std::mutex mutex_;
};

}  // namespace o03
