#include "mw/live_receiver.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <regex>
#include <sstream>
#include <vector>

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
  std::string manifest;                   // MPD za Shaku: svi kvaliteti (relativne putanje segmenata)
  std::vector<VideoRep> reps;             // video kvaliteti, od najvišeg bitrate-a ka najnižem
  int64_t audioBandwidth = 128000;
  int repIndex = -1;                      // kvalitet koji je izabrao ABR (cilj, javlja se UI-ju)
  std::string playerRep;                  // kvalitet koji plejer trenutno traži (Shaka prati middleware)
  Clock::time_point playerRepAt{};
  std::time_t availabilityStart = 0;
  std::map<std::string, std::shared_ptr<const std::string>> initVideo;   // init segment po kvalitetu
  std::shared_ptr<const std::string> initAudio;
  std::string audioCodec;
  std::optional<ChannelKey> currentKey, nextKey;
  struct Cached {
    std::map<std::string, std::string> video;   // kvalitet → dešifrovan video segment
    std::string audio;                          // audio je isti za sve kvalitete
  };
  std::map<int64_t, Cached> cache;        // n → dešifrovani segmenti

  const VideoRep* findRep(const std::string& id) const {
    for (const auto& r : reps)
      if (r.id == id) return &r;
    return nullptr;
  }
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

// ---- MPD head-end-a: video kvaliteti (adaptive streaming, Q-130)
std::string xmlAttr(const std::string& tag, const std::string& name) {
  std::smatch m;
  std::regex re("\\s" + name + "=\"([^\"]*)\"");
  return std::regex_search(tag, m, re) ? m[1].str() : std::string();
}

int64_t toInt(const std::string& text, int64_t fallback) {
  try {
    return text.empty() ? fallback : std::stoll(text);
  } catch (...) {
    return fallback;
  }
}

// Opseg AdaptationSet-a zadatog contentType-a: [begin, end).
std::pair<size_t, size_t> adaptationSet(const std::string& mpd, const std::string& contentType) {
  auto pos = mpd.find("contentType=\"" + contentType + "\"");
  if (pos == std::string::npos) return {std::string::npos, std::string::npos};
  auto begin = mpd.rfind("<AdaptationSet", pos);
  auto end = mpd.find("</AdaptationSet>", pos);
  if (begin == std::string::npos || end == std::string::npos) return {std::string::npos, std::string::npos};
  return {begin, end};
}

// Video kvaliteti iz MPD-a, sortirani od najvišeg bitrate-a. Stari kanal = jedan kvalitet "video".
std::vector<VideoRep> videoRepresentations(const std::string& mpd) {
  std::vector<VideoRep> reps;
  auto [begin, end] = adaptationSet(mpd, "video");
  if (begin != std::string::npos) {
    for (size_t pos = mpd.find("<Representation", begin); pos != std::string::npos && pos < end;
         pos = mpd.find("<Representation", pos + 1)) {
      size_t tagEnd = mpd.find('>', pos);
      if (tagEnd == std::string::npos || tagEnd > end) break;
      std::string tag = mpd.substr(pos, tagEnd - pos + 1);
      VideoRep rep;
      rep.id = xmlAttr(tag, "id");
      rep.codecs = xmlAttr(tag, "codecs");
      rep.width = int(toInt(xmlAttr(tag, "width"), 1920));
      rep.height = int(toInt(xmlAttr(tag, "height"), 1080));
      rep.bandwidth = toInt(xmlAttr(tag, "bandwidth"), 4500000);
      if (!rep.id.empty()) reps.push_back(rep);
    }
  }
  if (reps.empty()) reps.push_back({"video", 1920, 1080, 4500000, ""});
  std::stable_sort(reps.begin(), reps.end(), [](const VideoRep& a, const VideoRep& b) { return a.bandwidth > b.bandwidth; });
  return reps;
}

std::string audioAttr(const std::string& mpd, const std::string& name) {
  auto [begin, end] = adaptationSet(mpd, "audio");
  if (begin == std::string::npos) return {};
  std::string set = mpd.substr(begin, end - begin);
  auto pos = set.find("<Representation");
  return pos == std::string::npos ? std::string() : xmlAttr(set.substr(pos, set.find('>', pos) - pos + 1), name);
}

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
          {"manifest", localManifestUrl(s->channel.channelId)}, {"request_id", s->requestId}, {"quality", qualityJson(*s)}};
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
      json quality;
      {
        std::lock_guard<std::mutex> lock(s.mutex);
        quality = qualityJson(s);
      }
      events_.publish("ZAP_READY", {{"request_id", s.requestId}, {"channel_id", ch}, {"manifest", localManifestUrl(ch)},
                                    {"quality", quality}});
    } else {
      json quality;
      {
        std::lock_guard<std::mutex> lock(s.mutex);
        quality = qualityJson(s);
      }
      // Nosi i kvalitet: ako je kanal pokrenut tokom prekida, ZAP_READY nije ni poslat (UI inače ne bi znao kvalitet).
      events_.publish("SIGNAL_RESTORED", {{"channel_id", ch}, {"manifest", localManifestUrl(ch)}, {"quality", quality}});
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
  // Kvaliteti kanala (adaptive streaming, Q-130/Q-132). Shaka dobija MPD sa svim kvalitetima, a koji se
  // gleda bira middleware (AbrController) i javlja UI-ju (ZAP_READY / QUALITY_CHANGED).
  auto reps = videoRepresentations(mpd.body);
  int64_t audioBandwidth = toInt(audioAttr(mpd.body, "bandwidth"), 128000);
  std::string audioCodec = audioAttr(mpd.body, "codecs");
  auto start = abr_.choose(reps, -1, audioBandwidth, -1, config_.segmentSeconds);
  const VideoRep& rep = reps[start.index];

  std::string dir = headendDir(s.channel);
  auto initV = ott_.fetch(dir + "init-" + rep.id + ".mp4");
  auto initA = ott_.fetch(dir + "init-audio.mp4");
  if (!initV.ok() || !initA.ok()) return false;
  LOG_INFO("LIVE", s.channel.channelId << ": " << reps.size() << " video kvaliteta, početni " << rep.id << " ("
                                       << qualityLabel(rep.height) << ", procena "
                                       << int64_t(abr_.estimateBps() / 1000) << " kb/s)");

  std::lock_guard<std::mutex> lock(s.mutex);
  s.manifest = mpd.body;
  s.reps = std::move(reps);
  s.audioBandwidth = audioBandwidth;
  s.repIndex = int(start.index);
  s.availabilityStart = parseUtc(m[1]);
  s.initVideo[s.reps[start.index].id] = std::make_shared<const std::string>(initV.body);
  s.initAudio = std::make_shared<const std::string>(initA.body);
  s.audioCodec = audioCodec.empty() ? "mp4a.40.2" : audioCodec;
  return true;
}

// ---------------------------------------------------------------- kvalitet (adaptive streaming)
void LiveReceiver::setQualityCap(int height) {
  if (height != abr_.capHeight())
    LOG_INFO("LIVE", "ručni izbor kvaliteta: " << (height > 0 ? qualityLabel(height) : std::string("Auto")));
  abr_.setCapHeight(height);
}

// Poziva se sa zaključanim s.mutex.
json LiveReceiver::qualityJson(const Session& s) const {
  int cap = abr_.capHeight();
  json q = {{"auto", cap == 0}, {"cap_height", cap}, {"estimate_kbps", int64_t(abr_.estimateBps() / 1000)},
            {"levels", json::array()}};
  for (const auto& r : s.reps) q["levels"].push_back(r.height);
  if (s.repIndex >= 0 && size_t(s.repIndex) < s.reps.size()) {
    const auto& r = s.reps[size_t(s.repIndex)];
    q["rep_id"] = r.id;
    q["width"] = r.width;
    q["height"] = r.height;
    q["label"] = qualityLabel(r.height);
  }
  return q;
}

void LiveReceiver::applyDecision(Session& s, const AbrController::Decision& d) {
  if (d.reason == AbrController::Reason::None) return;
  json payload;
  std::string from, to;
  bool announce;
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    if (d.index >= s.reps.size()) return;
    // Isti nivo: javlja se samo ručna promena (osvežavanje oznake „Auto”), bez prelaska.
    if (int(d.index) == s.repIndex && d.reason != AbrController::Reason::Manual) return;
    from = s.repIndex >= 0 ? s.reps[size_t(s.repIndex)].id : "-";
    s.repIndex = int(d.index);
    to = s.reps[d.index].id;
    payload = qualityJson(s);
    announce = s.announcedReady;
  }
  payload["channel_id"] = s.channel.channelId;
  payload["reason"] = AbrController::toString(d.reason);
  LOG_INFO("LIVE", s.channel.channelId << ": kvalitet " << from << " → " << to << " ("
                                       << AbrController::toString(d.reason) << ", procena "
                                       << payload["estimate_kbps"].get<int64_t>() << " kb/s)");
  if (announce && s.running) events_.publish("QUALITY_CHANGED", payload);
}

// Kvalitet koji radna nit preuzima: onaj koji plejer upravo traži (snima se ono što se gleda, Q-132), ali
// najviše onaj koji je izabrao ABR — kad mreža oslabi, ne preuzima se viši kvalitet samo zato što plejer još
// nije prešao. Ako plejer ne traži segmente (npr. gleda se snimak dok Live snima) — izbor ABR-a.
std::string LiveReceiver::activeRep(Session& s) {
  std::lock_guard<std::mutex> lock(s.mutex);
  int target = std::max(0, s.repIndex);
  if (!s.playerRep.empty() && Clock::now() - s.playerRepAt < std::chrono::seconds(6)) {
    for (size_t i = 0; i < s.reps.size(); ++i)
      if (s.reps[i].id == s.playerRep && int(i) >= target) return s.playerRep;
  }
  return s.reps[size_t(target)].id;
}

std::shared_ptr<const std::string> LiveReceiver::ensureInit(Session& s, const std::string& repId) {
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    if (!s.findRep(repId)) return nullptr;
    auto it = s.initVideo.find(repId);
    if (it != s.initVideo.end()) return it->second;
  }
  auto init = ott_.fetch(headendDir(s.channel) + "init-" + repId + ".mp4");
  if (!init.ok()) return nullptr;
  auto ptr = std::make_shared<const std::string>(init.body);
  std::lock_guard<std::mutex> lock(s.mutex);
  s.initVideo[repId] = ptr;
  return ptr;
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
LiveReceiver::FetchResult LiveReceiver::fetchSegment(Session& s, int64_t number, const std::string& repId,
                                                     double* downloadSeconds) {
  std::lock_guard<std::mutex> fetchLock(s.fetchMutex);
  bool haveAudio = false;
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    auto it = s.cache.find(number);
    if (it != s.cache.end()) {
      if (it->second.video.count(repId)) return FetchResult::Ok;
      haveAudio = !it->second.audio.empty();   // isti segment u drugom kvalitetu: audio se ne preuzima ponovo
    }
  }
  auto initV = ensureInit(s, repId);
  if (!initV) return FetchResult::Network;
  std::string dir = headendDir(s.channel);
  // Video segment koji nije u najnižem kvalitetu prekida se već posle 1,25 × trajanja segmenta: na naglo
  // pogoršanoj mreži ABR odmah prelazi na niži kvalitet, umesto da 5 s čeka i proglasi „No Signal”.
  int timeoutMs = 0;
  {
    std::lock_guard<std::mutex> lock(s.mutex);
    if (!s.reps.empty() && s.reps.back().id != repId) timeoutMs = config_.segmentSeconds * 1250;
  }
  auto started = Clock::now();
  auto video = ott_.fetch(dir + repId + "/" + std::to_string(number) + ".m4s", timeoutMs);
  if (!video.ok()) {
    // Prekinuto preuzimanje (istek) je i dalje merenje: koliko je bajtova stiglo za to vreme — ABR zato
    // odmah skače na kvalitet koji mreža može da iznese, a ne pada stepenik po stepenik.
    double elapsed = std::chrono::duration<double>(Clock::now() - started).count();
    if (video.networkError() && !video.body.empty()) abr_.addSample(int64_t(video.body.size()), elapsed);
    // Za ABR je „presporo” samo istek preuzimanja; HTTP greška (npr. 503 tokom prekida) nije pitanje propusnosti.
    if (downloadSeconds) *downloadSeconds = video.networkError() ? elapsed : -1;
    return FetchResult::Network;
  }
  HttpResponse audio;
  if (!haveAudio) {
    audio = ott_.fetch(dir + "audio/" + std::to_string(number) + ".m4s");
    if (!audio.ok()) return FetchResult::Network;
  }
  double seconds = std::chrono::duration<double>(Clock::now() - started).count();
  abr_.addSample(int64_t(video.body.size() + audio.body.size()), seconds);   // merenje propusnosti (ABR)
  if (downloadSeconds) *downloadSeconds = seconds;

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
    std::optional<std::string> plainA = haveAudio ? std::optional<std::string>("") : crypto_.decryptLive(segment.encryptedAudio, *key);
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
    auto& entry = s.cache[number];
    entry.video[repId] = segment.plainVideo;
    if (!haveAudio) entry.audio = segment.plainAudio;
    while (s.cache.size() > kCacheSegments) s.cache.erase(s.cache.begin());
    const VideoRep* rep = s.findRep(repId);
    segment.initVideo = initV;
    segment.initAudio = s.initAudio;
    segment.videoCodec = rep && !rep->codecs.empty() ? rep->codecs : "avc1.4d4028";
    segment.audioCodec = s.audioCodec;
    segment.videoRepId = repId;
    if (rep) {
      segment.videoWidth = rep->width;
      segment.videoHeight = rep->height;
      segment.videoBandwidth = rep->bandwidth;
    }
    if (!haveAudio && number > s.lastDeliveredToSink) {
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
  // Broj segmenta nikad ispod 0: kada je head-end tek pokrenut (npr. scripts/run_demo.sh), live ivica je 0–1, pa bi
  // „ivica − kašnjenje” bio negativan segment koji ne postoji (404) — posle 5 s to je bio lažni „No Signal” pri startu.
  auto firstNumber = [&](int64_t n) { return std::max<int64_t>(0, n); };
  next = firstNumber(liveEdge(s) - config_.liveDelaySegments);
  auto lastGood = Clock::now();
  double lastDownload = -1;                             // trajanje poslednjeg preuzimanja (ABR)

  while (s.running) {
    int64_t edge = liveEdge(s);
    if (next > edge) {                                    // segment još nije objavljen
      sleepFor(200);
      continue;
    }
    if (next < edge - 10) next = edge - config_.liveDelaySegments;   // previše smo zaostali

    // Adaptive streaming: izbor kvaliteta pre svakog segmenta (TR-SW-30).
    std::vector<VideoRep> reps;
    int current;
    int64_t audioBandwidth;
    {
      std::lock_guard<std::mutex> lock(s.mutex);
      reps = s.reps;
      current = s.repIndex;
      audioBandwidth = s.audioBandwidth;
    }
    applyDecision(s, abr_.choose(reps, current, audioBandwidth, lastDownload, config_.segmentSeconds));
    double downloaded = -1;

    switch (fetchSegment(s, next, activeRep(s), &downloaded)) {
      case FetchResult::Ok:
        lastDownload = downloaded;
        lastGood = Clock::now();
        setState(s, LiveState::Playing);
        ++next;
        break;

      case FetchResult::WrongKey:                         // Q-107, Q-116: "No Signal", novi ključ na 2 s
        setState(s, LiveState::NoSignalWrongKey, "pogrešan ključ");
        sleepFor(config_.wrongKeyRetryMs);
        if (!s.running) return;
        refreshKeys(s);
        next = firstNumber(liveEdge(s));                  // signal uvek ide live (Q-108)
        break;

      case FetchResult::Network:
      case FetchResult::KeyUnavailable:
        // Segment nije stigao (npr. istek zahteva na sporoj mreži): za ABR se računa kao presporo preuzimanje,
        // pa se kvalitet spušta, a ne ostaje na onom koji mreža ne može da iznese.
        lastDownload = downloaded;
        if (Clock::now() - lastGood > std::chrono::milliseconds(config_.signalLostAfterMs))
          setState(s, LiveState::NoSignalNetwork, "nema validnog segmenta > 5 s");
        sleepFor(config_.signalRetryMs);                  // Q-33: ponovni pokušaj na 0,5 s
        bool noSignal;
        {
          std::lock_guard<std::mutex> lock(s.mutex);
          noSignal = s.state == LiveState::NoSignalNetwork || s.state == LiveState::NoSignalWrongKey;
        }
        if (noSignal) {
          next = firstNumber(liveEdge(s));                // posle prekida: odmah na live (Q-108)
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
  if (track == "audio") {
    std::lock_guard<std::mutex> lock(s->mutex);
    if (!s->initAudio) return std::nullopt;
    return *s->initAudio;
  }
  auto init = ensureInit(*s, track);                     // track = id kvaliteta iz MPD-a
  if (!init) return std::nullopt;
  return *init;
}

std::optional<std::string> LiveReceiver::mediaSegment(const std::string& channelId, const std::string& track,
                                                      int64_t number) {
  auto s = current();
  if (!s || s->channel.channelId != channelId) return std::nullopt;
  bool audio = track == "audio";
  std::string threadRep = activeRep(*s);                 // kvalitet koji radna nit preuzima
  bool aboveTarget = false;                              // plejer traži viši kvalitet od onog koji je izabrao ABR
  if (!audio) {
    std::lock_guard<std::mutex> lock(s->mutex);
    if (!s->findRep(track)) return std::nullopt;
    s->playerRep = track;                                // plejer je prešao na ovaj kvalitet
    s->playerRepAt = Clock::now();
    for (size_t i = 0; i < s->reps.size(); ++i)
      if (s->reps[i].id == track) aboveTarget = int(i) < s->repIndex;
  }
  auto lookup = [&]() -> std::optional<std::string> {
    auto it = s->cache.find(number);
    if (it == s->cache.end()) return std::nullopt;
    if (audio) return it->second.audio.empty() ? std::nullopt : std::optional<std::string>(it->second.audio);
    auto v = it->second.video.find(track);
    if (v == it->second.video.end()) return std::nullopt;
    return v->second;
  };
  {
    // Ako nit tek treba da preuzme ovaj segment (on je ispred nje ili ga upravo preuzima), sačekaj ga kratko.
    // Segment iza niti (npr. Shaka posle zapa traži jedan raniji) nit nikad neće doneti — ne čekamo 1,5 s
    // uzalud, nego ga odmah preuzimamo na zahtev (ispod).
    std::unique_lock<std::mutex> lock(s->mutex);
    if (!aboveTarget && number >= s->nextNumber)
      s->segmentReady.wait_for(lock, std::chrono::milliseconds(1500), [&] { return lookup().has_value() || !s->running; });
    if (auto found = lookup()) return found;
    if (s->state != LiveState::Playing) return std::nullopt;      // "No Signal": plejer dobija 404
    // Mreža je oslabila, a plejer još traži viši kvalitet: ne preuzima se na sporoj mreži (to bi zaustavilo i
    // Live i snimanje) — plejer dobija 404 i ponavlja zahtev, a do tada prelazi na kvalitet iz QUALITY_CHANGED.
    if (aboveTarget) return std::nullopt;
    // Segment ispred niti, u kvalitetu koji nit preuzima: donosi ga nit. Dodatno preuzimanje na zahtev bi na
    // sporoj mreži duplo opteretilo link i blokiralo nit (fetchMutex) — plejer ponavlja zahtev.
    if (number >= s->nextNumber && (audio || track == threadRep)) return std::nullopt;
  }
  // Plejer traži segment koji nit nije preuzela (stariji, ili u drugom kvalitetu) — preuzmi ga na zahtev.
  if (number > liveEdge(*s) || number < liveEdge(*s) - 25) return std::nullopt;
  if (fetchSegment(*s, number, audio ? activeRep(*s) : track) != FetchResult::Ok) return std::nullopt;
  std::lock_guard<std::mutex> lock(s->mutex);
  return lookup();
}

}  // namespace o03
