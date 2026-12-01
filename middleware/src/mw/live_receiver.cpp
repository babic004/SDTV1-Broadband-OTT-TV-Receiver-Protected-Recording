#include "mw/live_receiver.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <regex>
#include <sstream>

#include "util/log.h"

namespace o03 {

using nlohmann::json;
using Clock = std::chrono::steady_clock;

const char* toString(LiveState state) {
  switch (state) {
    case LiveState::Idle: return "idle";
    case LiveState::Starting: return "starting";
    case LiveState::Playing: return "playing";
    case LiveState::NoSignalNetwork: return "no_signal_network";
    case LiveState::NoSignalWrongKey: return "no_signal_wrong_key";
  }
  return "?";
}

// Stanje jednog "zap-a": jedan kanal, jedna radna nit.
struct LiveReceiver::Session {
  ChannelInfo channel;
  int64_t requestId = 0;
  std::atomic<bool> running{true};
  // Sledeći segment koji će radna nit preuzeti (ide samo napred). Segmente ispod ove granice nit više
  // neće doneti, pa mediaSegment() na njih ne čeka. -1 = nit još nije počela (čeka se).
  std::atomic<int64_t> nextNumber{-1};

  std::mutex mutex;                       // štiti sve ispod
  std::condition_variable segmentReady;
  LiveState state = LiveState::Starting;
  bool announcedReady = false;            // ZAP_READY je poslat
  std::string manifest;                   // MPD sa head-end-a (relativne putanje segmenata)
  std::time_t availabilityStart = 0;
  std::shared_ptr<const std::string> initVideo, initAudio;
  std::string videoCodec, audioCodec;
  std::optional<ChannelKey> currentKey, nextKey;
  std::map<int64_t, std::pair<std::string, std::string>> cache;   // n → (video, audio) dešifrovani
  int64_t lastDeliveredToSink = -1;
  std::mutex fetchMutex;                  // jedno preuzimanje u isto vreme (nit + zahtevi plejera)
};

namespace {

void sleepFor(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

std::time_t parseUtc(const std::string& text) {
  std::tm tm{};
  std::istringstream in(text);
  in >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
  return timegm(&tm);
}

std::string headendDir(const ChannelInfo& channel) {
  auto slash = channel.manifest.rfind('/');
  return slash == std::string::npos ? "/live/" + channel.channelId + "/" : channel.manifest.substr(0, slash + 1);
}

constexpr size_t kCacheSegments = 40;

}  // namespace

LiveReceiver::LiveReceiver(const Config& config, OttClient& ott, SystemCryptoPal& crypto, EventBus& events)
    : config_(config), ott_(ott), crypto_(crypto), events_(events) {}

LiveReceiver::~LiveReceiver() { stop(); }

std::shared_ptr<LiveReceiver::Session> LiveReceiver::current() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return session_;
}

void LiveReceiver::zap(const ChannelInfo& channel, int64_t requestId) {
  auto session = std::make_shared<Session>();
  session->channel = channel;
  session->requestId = requestId;
  std::shared_ptr<Session> old;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    old = session_;
    session_ = session;
  }
  if (old) {
    old->running = false;                 // stara nit sama završava (ne čekamo je — UI ostaje odziv)
    old->segmentReady.notify_all();
  }
  LOG_INFO("LIVE", "zap → " << channel.channelId << " (" << channel.name << "), request_id=" << requestId);
  std::thread(&LiveReceiver::run, this, session).detach();
}

void LiveReceiver::stop() {
  std::shared_ptr<Session> old;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    old = session_;
    session_.reset();
  }
  if (old) {
    old->running = false;
    old->segmentReady.notify_all();
  }
}

std::optional<std::string> LiveReceiver::currentChannelId() const {
  auto s = current();
  if (!s) return std::nullopt;
  return s->channel.channelId;
}

LiveState LiveReceiver::state() const {
  auto s = current();
  if (!s) return LiveState::Idle;
  std::lock_guard<std::mutex> lock(s->mutex);
  return s->state;
}

json LiveReceiver::status() const {
  auto s = current();
  if (!s) return {{"state", "idle"}, {"channel_id", nullptr}};
  std::lock_guard<std::mutex> lock(s->mutex);
  return {{"state", toString(s->state)}, {"channel_id", s->channel.channelId}, {"channel_name", s->channel.name},
          {"manifest", localManifestUrl(s->channel.channelId)}, {"request_id", s->requestId}};
}

std::string LiveReceiver::localManifestUrl(const std::string& channelId) const {
  return "http://" + config_.bind + ":" + std::to_string(config_.mediaPort) + "/media/live/" + channelId +
         "/manifest.mpd";
}

int64_t LiveReceiver::liveEdge(const Session& s) const {
  auto now = std::time(nullptr);
  return int64_t((now - s.availabilityStart) / config_.segmentSeconds) - 1;
}

void LiveReceiver::setState(Session& s, LiveState newState, const std::string& reason) {
  LiveState old;
  bool firstReady = false;
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    old = s.state;
    if (old == newState) return;
    s.state = newState;
    if (newState == LiveState::Playing && !s.announcedReady) {
      s.announcedReady = true;
      firstReady = true;
    }
  }
  LOG_INFO("LIVE", s.channel.channelId << ": " << toString(old) << " → " << toString(newState)
                                       << (reason.empty() ? "" : " (" + reason + ")"));
  if (!s.running) return;
  const std::string& ch = s.channel.channelId;
  bool wasLost = old == LiveState::NoSignalNetwork || old == LiveState::NoSignalWrongKey;
  if (newState == LiveState::Playing) {
    if (firstReady && !wasLost) {
      events_.publish("ZAP_READY", {{"request_id", s.requestId}, {"channel_id", ch}, {"manifest", localManifestUrl(ch)}});
    } else {
      events_.publish("SIGNAL_RESTORED", {{"channel_id", ch}, {"manifest", localManifestUrl(ch)}});
      if (sink_) sink_->onSignalRestored();
    }
  } else if (newState == LiveState::NoSignalNetwork || newState == LiveState::NoSignalWrongKey) {
    if (!wasLost) {
      events_.publish("SIGNAL_LOST", {{"channel_id", ch},
                                      {"reason", newState == LiveState::NoSignalNetwork ? "network" : "wrong_key"}});
      if (sink_) sink_->onSignalLost();
    }
  }
}

// ---------------------------------------------------------------- priprema: MPD, init segmenti, ključevi
bool LiveReceiver::prepareSession(Session& s) {
  auto mpd = ott_.fetch(s.channel.manifest);
  if (!mpd.ok()) return false;
  std::smatch m;
  static const std::regex astRe("availabilityStartTime=\"([^\"]+)\"");
  if (!std::regex_search(mpd.body, m, astRe)) {
    LOG_ERROR("LIVE", "MPD nema availabilityStartTime");
    return false;
  }
  static const std::regex codecsRe("codecs=\"([^\"]+)\"");
  std::vector<std::string> codecs;
  for (auto it = std::sregex_iterator(mpd.body.begin(), mpd.body.end(), codecsRe); it != std::sregex_iterator(); ++it)
    codecs.push_back((*it)[1]);

  std::string dir = headendDir(s.channel);
  auto initV = ott_.fetch(dir + "init-video.mp4");
  auto initA = ott_.fetch(dir + "init-audio.mp4");
  if (!initV.ok() || !initA.ok()) return false;

  std::lock_guard<std::mutex> lock(s.mutex);
  s.manifest = mpd.body;
  s.availabilityStart = parseUtc(m[1]);
  s.initVideo = std::make_shared<const std::string>(initV.body);
  s.initAudio = std::make_shared<const std::string>(initA.body);
  s.videoCodec = codecs.size() > 0 ? codecs[0] : "avc1.4d4028";
  s.audioCodec = codecs.size() > 1 ? codecs[1] : "mp4a.40.2";
  return true;
}

bool LiveReceiver::refreshKeys(Session& s) {
  ChannelKeys keys;
  auto status = ott_.channelKeys(s.channel.channelId, keys);
  if (status != OttStatus::Ok) {
    LOG_WARN("LIVE", "GET CHANNEL KEY nije uspeo za " << s.channel.channelId);
    return false;
  }
  std::lock_guard<std::mutex> lock(s.mutex);
  s.currentKey = keys.current;
  s.nextKey = keys.next;
  LOG_DEBUG("LIVE", "ključevi " << s.channel.channelId << ": current=" << keys.current.keyId
                                << " next=" << keys.next.keyId);
  return true;
}

// Ključ za key_id iz zaglavlja segmenta: trenutni, keširani sledeći (rotacija bez čekanja) ili novi GET.
std::optional<ChannelKey> LiveReceiver::keyFor(Session& s, int32_t keyId) {
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    if (s.currentKey && s.currentKey->keyId == keyId) return s.currentKey;
    if (s.nextKey && s.nextKey->keyId == keyId) {
      s.currentKey = s.nextKey;          // promote(next) — odmah, bez čekanja na REST
      s.nextKey.reset();
      LOG_INFO("LIVE", s.channel.channelId << ": rotacija ključa → key_id " << keyId);
    }
  }
  bool needRefresh;
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    needRefresh = !s.nextKey || !s.currentKey || s.currentKey->keyId != keyId;
  }
  if (needRefresh) refreshKeys(s);       // novi sledeći ključ (ili ključ koji nedostaje)
  std::lock_guard<std::mutex> lock(s.mutex);
  if (s.currentKey && s.currentKey->keyId == keyId) return s.currentKey;
  if (s.nextKey && s.nextKey->keyId == keyId) return s.nextKey;
  return std::nullopt;
}

// ---------------------------------------------------------------- jedan segment
LiveReceiver::FetchResult LiveReceiver::fetchSegment(Session& s, int64_t number) {
  std::lock_guard<std::mutex> fetchLock(s.fetchMutex);
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    if (s.cache.count(number)) return FetchResult::Ok;
  }
  std::string dir = headendDir(s.channel);
  auto video = ott_.fetch(dir + "video/" + std::to_string(number) + ".m4s");
  if (!video.ok()) return FetchResult::Network;
  auto audio = ott_.fetch(dir + "audio/" + std::to_string(number) + ".m4s");
  if (!audio.ok()) return FetchResult::Network;

  LiveSegment segment;
  segment.channelId = s.channel.channelId;
  segment.channelName = s.channel.name;
  segment.number = number;
  segment.channelEncrypted = s.channel.encrypted;
  segment.encryptedVideo = std::move(video.body);
  segment.encryptedAudio = std::move(audio.body);

  int32_t keyId = 0;
  try {
    keyId = std::stoi(video.header("x-key-id").empty() ? "0" : video.header("x-key-id"));
  } catch (...) {
  }

  if (!s.channel.encrypted || keyId == 0) {
    segment.key = ChannelKey::zero();
    segment.plainVideo = segment.encryptedVideo;
    segment.plainAudio = segment.encryptedAudio;
  } else {
    auto key = keyFor(s, keyId);
    if (!key) return FetchResult::KeyUnavailable;
    auto plainV = crypto_.decryptLive(segment.encryptedVideo, *key);
    auto plainA = crypto_.decryptLive(segment.encryptedAudio, *key);
    if (!plainV || !plainA) {
      LOG_WARN("LIVE", s.channel.channelId << ": segment " << number << " — provera moof/mdat ne prolazi (pogrešan ključ "
                                           << keyId << ")");
      return FetchResult::WrongKey;
    }
    segment.key = *key;
    segment.plainVideo = std::move(*plainV);
    segment.plainAudio = std::move(*plainA);
  }

  bool deliver = false;
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    s.cache[number] = {segment.plainVideo, segment.plainAudio};
    while (s.cache.size() > kCacheSegments) s.cache.erase(s.cache.begin());
    segment.initVideo = s.initVideo;
    segment.initAudio = s.initAudio;
    segment.videoCodec = s.videoCodec;
    segment.audioCodec = s.audioCodec;
    if (number > s.lastDeliveredToSink) {
      s.lastDeliveredToSink = number;
      deliver = true;
    }
  }
  s.segmentReady.notify_all();
  if (deliver && sink_ && s.running) sink_->onLiveSegment(segment);
  return FetchResult::Ok;
}

// ---------------------------------------------------------------- radna nit (Producer)
void LiveReceiver::run(std::shared_ptr<Session> session) {
  Session& s = *session;
  auto startedAt = Clock::now();

  // 1) MPD i init segmenti (ponovni pokušaj na 0,5 s; posle 5 s → "No Signal")
  while (s.running && !prepareSession(s)) {
    if (Clock::now() - startedAt > std::chrono::milliseconds(config_.signalLostAfterMs))
      setState(s, LiveState::NoSignalNetwork, "head-end nedostupan");
    sleepFor(config_.signalRetryMs);
  }
  if (!s.running) return;
  if (s.channel.encrypted) refreshKeys(s);

  std::atomic<int64_t>& next = s.nextNumber;            // vidljivo i mediaSegment()-u
  next = liveEdge(s) - config_.liveDelaySegments;
  auto lastGood = Clock::now();

  while (s.running) {
    int64_t edge = liveEdge(s);
    if (next > edge) {                                    // segment još nije objavljen
      sleepFor(200);
      continue;
    }
    if (next < edge - 10) next = edge - config_.liveDelaySegments;   // previše smo zaostali

    switch (fetchSegment(s, next)) {
      case FetchResult::Ok:
        lastGood = Clock::now();
        setState(s, LiveState::Playing);
        ++next;
        break;

      case FetchResult::WrongKey:                         // Q-107, Q-116: "No Signal", novi ključ na 2 s
        setState(s, LiveState::NoSignalWrongKey, "pogrešan ključ");
        sleepFor(config_.wrongKeyRetryMs);
        if (!s.running) return;
        refreshKeys(s);
        next = liveEdge(s);                               // signal uvek ide live (Q-108)
        break;

      case FetchResult::Network:
      case FetchResult::KeyUnavailable:
        if (Clock::now() - lastGood > std::chrono::milliseconds(config_.signalLostAfterMs))
          setState(s, LiveState::NoSignalNetwork, "nema validnog segmenta > 5 s");
        sleepFor(config_.signalRetryMs);                  // Q-33: ponovni pokušaj na 0,5 s
        bool noSignal;
        {
          std::lock_guard<std::mutex> lock(s.mutex);
          noSignal = s.state == LiveState::NoSignalNetwork || s.state == LiveState::NoSignalWrongKey;
        }
        if (noSignal) {
          next = liveEdge(s);                             // posle prekida: odmah na live (Q-108)
          if (s.channel.encrypted) refreshKeys(s);
        }
        break;
    }
  }
  LOG_DEBUG("LIVE", "nit za " << s.channel.channelId << " završena");
}

// ---------------------------------------------------------------- I_LocalMediaStream
std::optional<std::string> LiveReceiver::manifest(const std::string& channelId) {
  auto s = current();
  if (!s || s->channel.channelId != channelId) return std::nullopt;
  std::lock_guard<std::mutex> lock(s->mutex);
  if (s->manifest.empty()) return std::nullopt;
  return s->manifest;
}

std::optional<std::string> LiveReceiver::initSegment(const std::string& channelId, const std::string& track) {
  auto s = current();
  if (!s || s->channel.channelId != channelId) return std::nullopt;
  std::lock_guard<std::mutex> lock(s->mutex);
  auto ptr = track == "video" ? s->initVideo : s->initAudio;
  if (!ptr) return std::nullopt;
  return *ptr;
}

std::optional<std::string> LiveReceiver::mediaSegment(const std::string& channelId, const std::string& track,
                                                      int64_t number) {
  auto s = current();
  if (!s || s->channel.channelId != channelId) return std::nullopt;
  auto lookup = [&]() -> std::optional<std::string> {
    auto it = s->cache.find(number);
    if (it == s->cache.end()) return std::nullopt;
    return track == "video" ? it->second.first : it->second.second;
  };
  {
    // Ako nit tek treba da preuzme ovaj segment (on je ispred nje ili ga upravo preuzima), sačekaj ga kratko.
    // Segment iza niti (npr. Shaka posle zapa traži jedan raniji) nit nikad neće doneti — ne čekamo 1,5 s
    // uzalud, nego ga odmah preuzimamo na zahtev (ispod).
    std::unique_lock<std::mutex> lock(s->mutex);
    if (number >= s->nextNumber)
      s->segmentReady.wait_for(lock, std::chrono::milliseconds(1500),
                               [&] { return s->cache.count(number) || !s->running; });
    if (auto found = lookup()) return found;
    if (s->state != LiveState::Playing) return std::nullopt;      // "No Signal": plejer dobija 404
  }
  // Plejer traži segment koji nit nije preuzela (npr. stariji) — preuzmi ga na zahtev.
  if (number > liveEdge(*s) || number < liveEdge(*s) - 25) return std::nullopt;
  if (fetchSegment(*s, number) != FetchResult::Ok) return std::nullopt;
  std::lock_guard<std::mutex> lock(s->mutex);
  return lookup();
}

}  // namespace o03
