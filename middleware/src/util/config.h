// Konfiguracija prijemnika iz config/receiver.json (interfaces.md Sek. 7).
#pragma once
#include <filesystem>
#include <string>

namespace o03 {

namespace fs = std::filesystem;

struct Config {
  std::string headendUrl = "http://127.0.0.1:8080";
  std::string bind = "127.0.0.1";
  int apiPort = 8090;
  int mediaPort = 8091;

  // Apsolutne putanje (razrešene u odnosu na data_root).
  fs::path dataRoot;
  fs::path recordingsDir;
  fs::path sysMemKeysDir;
  fs::path sessionTokenFile;
  fs::path settingsFile;
  fs::path channelCacheFile;
  fs::path scheduleFile;
  fs::path logsDir;

  // Putanje u repozitorijumu.
  fs::path webRoot;          // statički Web UI
  fs::path signalLostDir;    // "SIGNAL LOST" segment (Q-125)

  int httpTimeoutMs = 5000;
  int signalLostAfterMs = 5000;
  int signalRetryMs = 500;
  int wrongKeyRetryMs = 2000;
  int epgRefreshMin = 30;
  int channelListTtlMin = 30;
  int minFreeMb = 500;
  int warnFreeMinutes = 60;     // upozorenje kada procena preostalog snimanja padne ispod (REQ-24, Q-135)
  int segmentSeconds = 2;
  int liveDelaySegments = 3;   // Q-51: start 3 segmenta iza live ivice
  bool debugLog = false;

  // Učitava fajl; repoRoot služi za web/ i assets/. Baca std::runtime_error ako fajl ne postoji.
  static Config load(const fs::path& configFile, const fs::path& repoRoot);
};

}  // namespace o03
