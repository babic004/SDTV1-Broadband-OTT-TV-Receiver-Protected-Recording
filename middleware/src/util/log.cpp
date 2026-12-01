#include "util/log.h"

#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>

namespace o03::log {
namespace {

std::mutex g_mutex;
std::ofstream g_file;
bool g_debug = false;

const char* levelName(Level level) {
  switch (level) {
    case Level::Debug: return "DEBUG";
    case Level::Info: return "INFO ";
    case Level::Warn: return "WARN ";
    case Level::Error: return "ERROR";
  }
  return "?";
}

std::string timestamp() {
  using namespace std::chrono;
  auto now = system_clock::now();
  auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
  std::time_t t = system_clock::to_time_t(now);
  std::tm local{};
  localtime_r(&t, &local);
  std::ostringstream out;
  out << std::put_time(&local, "%Y-%m-%dT%H:%M:%S") << '.' << std::setw(3) << std::setfill('0') << ms.count();
  return out.str();
}

}  // namespace

void init(const std::string& logFile, bool debug) {
  std::lock_guard<std::mutex> lock(g_mutex);
  g_debug = debug;
  if (!logFile.empty()) g_file.open(logFile, std::ios::app);
}

void write(Level level, const std::string& module, const std::string& message) {
  if (level == Level::Debug && !g_debug) return;
  std::string line = timestamp() + " " + levelName(level) + " " + module + " " + message;
  std::lock_guard<std::mutex> lock(g_mutex);
  (level >= Level::Warn ? std::cerr : std::cout) << line << std::endl;
  if (g_file.is_open()) g_file << line << std::endl;
}

}  // namespace o03::log
