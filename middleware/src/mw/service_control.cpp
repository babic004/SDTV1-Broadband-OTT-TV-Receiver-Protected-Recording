#include "mw/service_control.h"

#include <algorithm>

namespace o03 {

using nlohmann::json;

void ServiceControl::setChannels(const json& channels) {
  std::vector<ChannelInfo> list;
  for (const auto& c : channels) {
    list.push_back({c.at("channel_id").get<std::string>(), c.value("number", 0), c.value("name", ""),
                    c.value("manifest", ""), c.value("encrypted", true)});
  }
  std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.number < b.number; });
  std::lock_guard<std::mutex> lock(mutex_);
  channels_ = std::move(list);
}

std::vector<ChannelInfo> ServiceControl::channels() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return channels_;
}

std::optional<ChannelInfo> ServiceControl::findById(const std::string& channelId) const {
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& c : channels_)
    if (c.channelId == channelId) return c;
  return std::nullopt;
}

std::optional<ChannelInfo> ServiceControl::findByNumber(int number) const {
  std::lock_guard<std::mutex> lock(mutex_);
  for (const auto& c : channels_)
    if (c.number == number) return c;
  return std::nullopt;
}

json ServiceControl::toJson() const {
  json out = json::array();
  for (const auto& c : channels()) {
    out.push_back({{"channel_id", c.channelId}, {"number", c.number}, {"name", c.name},
                   {"manifest", c.manifest}, {"encrypted", c.encrypted}});
  }
  return out;
}

bool ServiceControl::empty() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return channels_.empty();
}

}  // namespace o03
