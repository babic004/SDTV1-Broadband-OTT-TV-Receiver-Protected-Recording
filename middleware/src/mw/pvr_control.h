// PVR Control (TR-SW-10..23; SEQ-4, SEQ-5; dijagram stanja ST-2; format snimka: interfaces.md Sek. 6).
//
// Snimak = direktorijum sa periodima (AD-04) i odvojenim video/audio segmentima (AD-08):
//   <lokacija>/<naziv>/recording.json, p000/init-video.mp4, p000/video/000000.m4s, ...
// Tabela ključeva je u sistemskoj memoriji i piše je samo I_SystemCryptoPAL.
#pragma once
#include <atomic>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "mw/event_bus.h"
#include "mw/live_receiver.h"
#include "pal/storage_pal.h"
#include "pal/system_crypto_pal.h"
#include "util/config.h"

namespace o03 {

namespace fs = std::filesystem;

// Rezultat komande — prevodi se direktno u HTTP odgovor.
struct OpResult {
  int status = 200;
  std::string code;       // npr. "NAME_EXISTS", prazno ako je uspeh
  std::string message;    // tekst za korisnika
  nlohmann::json data = nlohmann::json::object();

  static OpResult ok(nlohmann::json data = nlohmann::json::object()) { return {200, "", "", std::move(data)}; }
  static OpResult error(int status, std::string code, std::string message) {
    return {status, std::move(code), std::move(message), nlohmann::json::object()};
  }
};

struct RecordingPeriod {
  std::string dir;               // "p000"
  std::string kind;              // "channel" ili "signal_lost"
  std::string channelId;
  int64_t startIndex = 0;        // indeks prvog segmenta perioda u celom snimku
  int64_t firstLocal = 0;        // broj prvog fajla (posle Cut-a sa početka može biti > 0)
  int64_t count = 0;
  uint32_t videoTimescale = 12800, audioTimescale = 48000;
  uint64_t videoPto = 0, audioPto = 0;   // tfdt prvog sačuvanog segmenta
  std::string videoCodec = "avc1.4d4028", audioCodec = "mp4a.40.2";
  // Video kvalitet perioda (adaptive streaming, Q-132): promena kvaliteta tokom snimanja = novi period.
  std::string repId;              // "" kod starih snimaka i „SIGNAL LOST” perioda
  int width = 1920, height = 1080;
  int64_t bandwidth = 4500000;
};

struct RecordingMeta {
  std::string id, name, owner, channelName, program, startedAt, status;   // status: recording | done
  std::vector<RecordingPeriod> periods;
  fs::path dir;                  // ne čuva se u JSON-u (izvodi se iz lokacije fajla)

  int64_t totalSegments() const;
  nlohmann::json toJson() const;
  static std::optional<RecordingMeta> fromJson(const nlohmann::json& j, const fs::path& dir);
};

enum class RecState { Idle, Recording, Paused, NoSignal };
const char* toString(RecState state);

// Ime za snimak: "YYYY:MM:DD_HH:MM_<Kanal>" (Q-58). Izdvojeno radi jediničnih testova.
std::string defaultRecordingName(const std::string& channelName, std::time_t when);
std::string sanitizeName(const std::string& text);

class PvrControl : public LiveSegmentSink {
 public:
  PvrControl(const Config& config, SystemCryptoPal& crypto, StoragePal& storage, EventBus& events);
  ~PvrControl() override;

  // ---- komande snimanja
  OpResult start(const std::string& owner, const ChannelInfo& channel, const std::string& program,
                 const std::string& location, const std::string& name = "");
  OpResult pause();
  OpResult resume();
  OpResult stop(const std::string& reason = "user");
  OpResult save(const std::string& recordingId, const std::string& owner, const std::string& name,
                const std::string& location);
  RecState state() const;
  nlohmann::json status() const;
  std::optional<std::string> activeRecordingId() const;

  // ---- LiveSegmentSink (poziva LiveReceiver)
  void onLiveSegment(const LiveSegment& segment) override;
  void onSignalLost() override;
  void onSignalRestored() override;

  // ---- biblioteka snimaka
  nlohmann::json list(const std::string& owner) const;
  nlohmann::json storageStats(const std::string& owner) const;
  OpResult copy(const std::string& recordingId, const std::string& owner, const std::string& name,
                const std::string& location);
  OpResult cut(const std::string& recordingId, const std::string& owner, const std::string& side, double seconds);
  OpResult remove(const std::string& recordingId, const std::string& owner);

  // ---- reprodukcija (SEQ-5)
  OpResult openPlayback(const std::string& recordingId, const std::string& owner);
  std::optional<std::string> playbackManifest(const std::string& recordingId) const;
  std::optional<std::string> playbackInit(const std::string& recordingId, const std::string& period,
                                          const std::string& track) const;
  // status: 200 + podaci, 404 ne postoji, 403 greška ključa (KEY_ERROR se objavljuje jednom po reprodukciji)
  std::pair<int, std::string> playbackSegment(const std::string& recordingId, const std::string& period,
                                              const std::string& track, int64_t localIndex);

 private:
  std::vector<RecordingMeta> scanRecordings() const;
  std::optional<RecordingMeta> findRecording(const std::string& recordingId) const;
  bool saveMeta(const RecordingMeta& meta) const;
  fs::path uniqueDirectory(const fs::path& parent, const std::string& name) const;

  void writerLoop();       // Consumer pvrQueue-a
  void slateLoop();        // "SIGNAL LOST" segmenti na 2 s (Q-35, Q-124, Q-125)
  void writeLiveSegment(const LiveSegment& segment);
  void writeSlateSegment();
  RecordingPeriod& openPeriod(const std::string& kind, const std::string& channelId, const std::string& initVideo,
                              const std::string& initAudio, uint64_t videoPto, uint64_t audioPto,
                              const std::string& videoCodec, const std::string& audioCodec);
  void appendSegment(RecordingPeriod& period, const std::string& video, const std::string& audio,
                     const std::string& channelId, const ChannelKey& key);
  void finishRecording(const std::string& reason);

  const Config& config_;
  SystemCryptoPal& crypto_;
  StoragePal& storage_;
  EventBus& events_;

  // Stanje snimanja (štiti mutex_).
  mutable std::mutex mutex_;
  RecState state_ = RecState::Idle;
  std::optional<RecordingMeta> active_;
  bool needNewPeriod_ = true;
  bool spaceWarned_ = false;          // upozorenje „malo prostora” je poslato za aktivni snimak
  int64_t lastLiveNumber_ = -1;
  std::string lastChannelId_;
  ChannelKey localKey_;               // lokalni ključ za nekriptovan kanal (key_id < 0)
  int32_t nextLocalKeyId_ = -1;
  std::string lastStoppedId_;

  // pvrQueue (Producer: LiveReceiver, Consumer: writerLoop)
  std::mutex queueMutex_;
  std::condition_variable queueCv_;
  std::deque<LiveSegment> queue_;
  std::atomic<bool> running_{true};
  std::thread writer_, slate_;

  // "SIGNAL LOST" segment (učitava se jednom).
  std::string slateInitVideo_, slateInitAudio_, slateVideo_, slateAudio_;

  // Reprodukcija: KEY_ERROR objavljujemo jednom po otvaranju.
  std::mutex playbackMutex_;
  std::string keyErrorReportedFor_;
};

}  // namespace o03
