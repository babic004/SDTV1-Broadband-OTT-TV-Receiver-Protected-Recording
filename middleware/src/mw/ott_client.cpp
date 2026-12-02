#include "mw/ott_client.h"

#include "util/log.h"

namespace o03 {

using nlohmann::json;

void OttClient::setToken(const std::string& token) {
  std::lock_guard<std::mutex> lock(mutex_);
  token_ = token;
}

std::string OttClient::token() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return token_;
}

OttStatus OttClient::statusOf(const HttpResponse& response) {
  if (response.networkError() || response.status == 503) return OttStatus::NoSignal;
  if (response.status == 401) return OttStatus::Unauthorized;
  if (response.status == 409) return OttStatus::NotEncrypted;
  if (!response.ok()) return OttStatus::Error;
  return OttStatus::Ok;
}

OttStatus OttClient::login(const std::string& username, const std::string& password, std::string& tokenOut) {
  json body = {{"username", username}, {"password", password}};
  auto response = http_.postJson(baseUrl_ + "/api/v1/auth/login", body.dump());
  auto status = statusOf(response);
  if (status == OttStatus::Unauthorized) return OttStatus::InvalidCredentials;
  if (status != OttStatus::Ok) return status;
  try {
    tokenOut = json::parse(response.body).at("token").get<std::string>();
  } catch (...) {
    return OttStatus::Error;
  }
  setToken(tokenOut);
  return OttStatus::Ok;
}

OttStatus OttClient::services(json& channelsOut) {
  auto response = http_.get(baseUrl_ + "/api/v1/services", token());
  auto status = statusOf(response);
  if (status == OttStatus::Ok) channelsOut = json::parse(response.body).at("channels");
  return status;
}

OttStatus OttClient::epg(json& epgOut) {
  auto response = http_.get(baseUrl_ + "/api/v1/epg", token());
  auto status = statusOf(response);
  if (status == OttStatus::Ok) epgOut = json::parse(response.body);
  return status;
}

OttStatus OttClient::channelKeys(const std::string& channelId, ChannelKeys& keysOut) {
  auto response = http_.get(baseUrl_ + "/api/v1/channels/" + channelId + "/key", token());
  auto status = statusOf(response);
  if (status != OttStatus::Ok) return status;
  try {
    auto j = json::parse(response.body);
    auto current = ChannelKey::fromHex(j["current"]["key_id"], j["current"]["key_hex"]);
    auto next = ChannelKey::fromHex(j["next"]["key_id"], j["next"]["key_hex"]);
    if (!current || !next) return OttStatus::Error;
    keysOut = {*current, *next};
    return OttStatus::Ok;
  } catch (...) {
    return OttStatus::Error;
  }
}

HttpResponse OttClient::fetch(const std::string& pathOrUrl, int timeoutMs) const {
  return http_.get(pathOrUrl.rfind("http", 0) == 0 ? pathOrUrl : baseUrl_ + pathOrUrl, "", timeoutMs);
}

}  // namespace o03
