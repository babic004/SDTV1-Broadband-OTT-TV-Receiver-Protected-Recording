// Jednostavan log: jedna linija po događaju — "ISO-vreme NIVO modul poruka" (interfaces.md Sek. 8, Q-48).
// Upotreba:  LOG_INFO("PVR", "snimanje počelo: " << name);
#pragma once
#include <sstream>
#include <string>

namespace o03::log {

enum class Level { Debug, Info, Warn, Error };

void init(const std::string& logFile, bool debug);
void write(Level level, const std::string& module, const std::string& message);

}  // namespace o03::log

#define O03_LOG(level, module, expr)                          \
  do {                                                        \
    std::ostringstream o03_log_stream_;                       \
    o03_log_stream_ << expr;                                  \
    ::o03::log::write(level, module, o03_log_stream_.str());  \
  } while (0)

#define LOG_DEBUG(module, expr) O03_LOG(::o03::log::Level::Debug, module, expr)
#define LOG_INFO(module, expr) O03_LOG(::o03::log::Level::Info, module, expr)
#define LOG_WARN(module, expr) O03_LOG(::o03::log::Level::Warn, module, expr)
#define LOG_ERROR(module, expr) O03_LOG(::o03::log::Level::Error, module, expr)
