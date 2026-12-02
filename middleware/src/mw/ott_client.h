// I_OttMiddlewareClient — klijent ka head-end REST API-ju (interfaces.md Sek. 2.1).
#pragma once
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

#include "pal/http_client.h"
#include "pal/system_crypto_pal.h"

namespace o03 {

enum class OttStatus { Ok, InvalidCredentials, Unauthorized, NoSignal, NotEncrypted, Error };

struct ChannelKeys {
  ChannelKey current;
  ChannelKey next;
};

class OttClient {
 public:
  OttClient(const HttpClient& http, std::string baseUrl) : http_(http), baseUrl_(std::move(baseUrl)) {}

  void setToken(const std::string& token);
  std::string token() const;

  OttStatus login(const std::string& username, const std::string& password, std::string& tokenOut);
  OttStatus services(nlohmann::json& channelsOut);
  OttStatus epg(nlohmann::json& epgOut);
  OttStatus channelKeys(const std::string& channelId, ChannelKeys& keysOut);

  // Mediji (bez tokena).
  HttpResponse fetch(const std::string& pathOrUrl, int timeoutMs = 0) const;
  std::string absoluteUrl(const std::string& path) const { return baseUrl_ + path; }

 private:
  static OttStatus statusOf(const HttpResponse& response);
  const HttpClient& http_;
  std::string baseUrl_;
  mutable std::mutex mutex_;
  std::string token_;
};

}  // namespace o03
