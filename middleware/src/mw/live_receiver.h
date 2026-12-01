// Player & Route Manager + Stream RX (TR-SW-05..09; SEQ-2, SEQ-3; dijagram stanja ST-3).
//
// Za aktivni kanal jedna radna nit (Producer):
//   prati live ivicu head-end-a → preuzima video+audio segment n → XOR dešifrovanje (I_SystemCryptoPAL)
//   → provera moof/mdat → keš segmenata (Consumer je I_LocalMediaStream / Shaka Player) → PVR (snimanje).
// Stanja: Starting → Playing ↔ NoSignalNetwork / NoSignalWrongKey (Q-33, Q-34, Q-108, Q-116).
#pragma once
#include <atomic>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <thread>

#include "mw/event_bus.h"
#include "mw/ott_client.h"
#include "mw/service_control.h"
#include "pal/system_crypto_pal.h"
#include "util/config.h"

namespace o03 {

// Jedan segment Live programa, onako kako ga PVR upisuje.
struct LiveSegment {
  std::string channelId;
  std::string channelName;
  int64_t number = 0;                   // broj segmenta na head-end-u (n)
  bool channelEncrypted = true;
  ChannelKey key;                       // ključ kojim je segment šifrovan (key_id 0 za CH4)
  std::string encryptedVideo, encryptedAudio;   // bajtovi kako su stigli (za CH4 = nešifrovani)
  std::string plainVideo, plainAudio;           // dešifrovani (za čitanje tfdt)
  std::shared_ptr<const std::string> initVideo, initAudio;
  std::string videoCodec, audioCodec;
};

// PVR Control implementira ovaj interfejs (Observer).
class LiveSegmentSink {
 public:
  virtual ~LiveSegmentSink() = default;
  virtual void onLiveSegment(const LiveSegment& segment) = 0;
  virtual void onSignalLost() = 0;
  virtual void onSignalRestored() = 0;
};

enum class LiveState { Idle, Starting, Playing, NoSignalNetwork, NoSignalWrongKey };
const char* toString(LiveState state);

class LiveReceiver {
 public:
  LiveReceiver(const Config& config, OttClient& ott, SystemCryptoPal& crypto, EventBus& events);
  ~LiveReceiver();

  void setSink(LiveSegmentSink* sink) { sink_ = sink; }

  void zap(const ChannelInfo& channel, int64_t requestId);   // prelazak na kanal (SEQ-2)
  void stop();                                              // npr. Log Out

  std::optional<std::string> currentChannelId() const;
  LiveState state() const;
  bool hasSignal() const { return state() == LiveState::Playing; }
  nlohmann::json status() const;
  std::string localManifestUrl(const std::string& channelId) const;

  // ---- za I_LocalMediaStream
  std::optional<std::string> manifest(const std::string& channelId);
  std::optional<std::string> initSegment(const std::string& channelId, const std::string& track);
  std::optional<std::string> mediaSegment(const std::string& channelId, const std::string& track, int64_t number);

 private:
  struct Session;
  enum class FetchResult { Ok, Network, WrongKey, KeyUnavailable };

  void run(std::shared_ptr<Session> session);
  bool prepareSession(Session& s);
  FetchResult fetchSegment(Session& s, int64_t number);
  bool refreshKeys(Session& s);
  std::optional<ChannelKey> keyFor(Session& s, int32_t keyId);
  int64_t liveEdge(const Session& s) const;
  void setState(Session& s, LiveState newState, const std::string& reason = "");
  std::shared_ptr<Session> current() const;

  const Config& config_;
  OttClient& ott_;
  SystemCryptoPal& crypto_;
  EventBus& events_;
  LiveSegmentSink* sink_ = nullptr;

  mutable std::mutex mutex_;
  std::shared_ptr<Session> session_;
};

}  // namespace o03
