// O03 — lokalni middleware prijemnika (Grupa 7).
//
// Pokretanje:  ./o03_receiver [config/receiver.json]
// Sastavlja module po slojevima (architecture_design.md) i pokreće dva HTTP servera:
//   127.0.0.1:8090 — Web UI + REST + SSE (C&C)      127.0.0.1:8091 — mediji (Data)
#include <csignal>
#include <filesystem>
#include <iostream>
#include <thread>

#include "api/local_media_stream.h"
#include "api/web_control_api.h"
#include "mw/epg_control.h"
#include "mw/event_bus.h"
#include "mw/live_receiver.h"
#include "mw/ott_client.h"
#include "mw/pvr_control.h"
#include "mw/receiver.h"
#include "mw/reminder.h"
#include "mw/service_control.h"
#include "mw/setup.h"
#include "pal/http_client.h"
#include "pal/storage_pal.h"
#include "pal/system_crypto_pal.h"
#include "util/config.h"
#include "util/log.h"

namespace fs = std::filesystem;

namespace {
httplib::Server* g_api = nullptr;
httplib::Server* g_media = nullptr;
void onSignal(int) {
  if (g_api) g_api->stop();
  if (g_media) g_media->stop();
}

// Koren repozitorijuma: direktorijum u kome je config/receiver.json.
fs::path repoRootFor(const fs::path& configFile) { return fs::absolute(configFile).parent_path().parent_path(); }
}  // namespace

int main(int argc, char** argv) {
  using namespace o03;
  fs::path configFile = argc > 1 ? fs::path(argv[1]) : fs::path("config/receiver.json");

  Config config;
  try {
    config = Config::load(configFile, repoRootFor(configFile));
  } catch (const std::exception& e) {
    std::cerr << "Greška u konfiguraciji: " << e.what() << std::endl;
    return 1;
  }
  fs::create_directories(config.logsDir);
  log::init((config.logsDir / "mw.log").string(), config.debugLog);
  LOG_INFO("MAIN", "data_root = " << config.dataRoot.string() << ", head-end = " << config.headendUrl);

  // ---- PAL
  HttpClient::globalInit();
  HttpClient http(config.httpTimeoutMs);
  StoragePal storage(config.dataRoot);
  SystemCryptoPal crypto(config.sysMemKeysDir);

  // ---- Middleware
  EventBus events;
  OttClient ott(http, config.headendUrl);
  Setup setup(config);
  ServiceControl services;
  EpgControl epg(ott, config.epgRefreshMin);
  LiveReceiver live(config, ott, crypto, events);
  PvrControl pvr(config, crypto, storage, events);
  live.setSink(&pvr);
  Reminder reminder(config, storage, events);
  Receiver receiver(config, setup, ott, services, epg, live, pvr, reminder, storage, events);
  receiver.restoreSession();
  reminder.startThread();

  // ---- HTTP (API sloj)
  httplib::Server apiServer, mediaServer;
  apiServer.new_task_queue = [] { return new httplib::ThreadPool(16); };
  mediaServer.new_task_queue = [] { return new httplib::ThreadPool(16); };
  WebControlApi api(config, receiver, events);
  api.registerRoutes(apiServer);
  LocalMediaStream media(config, live, pvr);
  media.registerRoutes(mediaServer);

  g_api = &apiServer;
  g_media = &mediaServer;
  std::signal(SIGINT, onSignal);
  std::signal(SIGTERM, onSignal);

  std::thread mediaThread([&] {
    if (!mediaServer.listen(config.bind, config.mediaPort))
      LOG_ERROR("MAIN", "port " << config.mediaPort << " nije dostupan");
  });
  LOG_INFO("MAIN", "Web UI i API: http://" << config.bind << ":" << config.apiPort
                                          << "  |  mediji: http://" << config.bind << ":" << config.mediaPort);
  if (!apiServer.listen(config.bind, config.apiPort)) LOG_ERROR("MAIN", "port " << config.apiPort << " nije dostupan");
  mediaServer.stop();
  mediaThread.join();
  live.stop();
  epg.stop();
  LOG_INFO("MAIN", "kraj rada");
  return 0;
}
