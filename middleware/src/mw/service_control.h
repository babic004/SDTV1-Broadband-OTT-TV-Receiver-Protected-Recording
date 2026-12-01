// Service Control + Service List — lista kanala (iz GET SERVICES ili keša) i pretraga po broju/ID-u.
#pragma once
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

namespace o03 {

struct ChannelInfo {
  std::string channelId;
  int number = 0;
  std::string name;
  std::string manifest;     // putanja na head-end-u, npr. /live/ch1/manifest.mpd
  bool encrypted = true;
};

class ServiceControl {
 public:
  void setChannels(const nlohmann::json& channels);
  std::vector<ChannelInfo> channels() const;
  std::optional<ChannelInfo> findById(const std::string& channelId) const;
  std::optional<ChannelInfo> findByNumber(int number) const;
  nlohmann::json toJson() const;
  bool empty() const;

 private:
  mutable std::mutex mutex_;
  std::vector<ChannelInfo> channels_;
};

}  // namespace o03
