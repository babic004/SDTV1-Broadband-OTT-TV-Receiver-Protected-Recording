// Event Bus (Observer) — moduli objavljuju događaje, a SSE endpoint ih šalje Web UI-ju (interfaces.md Sek. 4.1).
#pragma once
#include <chrono>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <nlohmann/json.hpp>
#include <string>

namespace o03 {

class EventBus {
 public:
  void publish(const std::string& name, const nlohmann::json& data);

  // SSE pretplatnik: svaki otvoreni EventSource u pregledaču dobija svoj red događaja.
  int subscribe();
  void unsubscribe(int id);
  // Čeka sledeći događaj (već formatiran kao SSE tekst). false ako je istekao timeout.
  bool waitNext(int id, std::string& sseText, std::chrono::milliseconds timeout);

 private:
  std::mutex mutex_;
  std::condition_variable cv_;
  std::map<int, std::deque<std::string>> queues_;
  int nextId_ = 1;
};

}  // namespace o03
