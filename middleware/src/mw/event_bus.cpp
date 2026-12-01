#include "mw/event_bus.h"

#include "util/log.h"

namespace o03 {

void EventBus::publish(const std::string& name, const nlohmann::json& data) {
  std::string text = "event: " + name + "\ndata: " + data.dump() + "\n\n";
  LOG_INFO("EVENT", name << " " << data.dump());
  {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [id, queue] : queues_) {
      queue.push_back(text);
      if (queue.size() > 200) queue.pop_front();   // spor klijent ne sme da zauzme svu memoriju
    }
  }
  cv_.notify_all();
}

int EventBus::subscribe() {
  std::lock_guard<std::mutex> lock(mutex_);
  int id = nextId_++;
  queues_[id];
  return id;
}

void EventBus::unsubscribe(int id) {
  std::lock_guard<std::mutex> lock(mutex_);
  queues_.erase(id);
}

bool EventBus::waitNext(int id, std::string& sseText, std::chrono::milliseconds timeout) {
  std::unique_lock<std::mutex> lock(mutex_);
  bool ready = cv_.wait_for(lock, timeout, [&] {
    auto it = queues_.find(id);
    return it == queues_.end() || !it->second.empty();
  });
  auto it = queues_.find(id);
  if (!ready || it == queues_.end() || it->second.empty()) return false;
  sseText = std::move(it->second.front());
  it->second.pop_front();
  return true;
}

}  // namespace o03
