#include "mw/pvr_control.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "util/files.h"
#include "util/log.h"
#include "util/mp4.h"

namespace o03 {

using nlohmann::json;

namespace {

constexpr const char* kMetaFile = "recording.json";
constexpr size_t kQueueLimit = 16;               // pvrQueue (Q-50)
constexpr double kMegabytesPerMinute = (4'500'000.0 + 128'000.0) / 8.0 * 60.0 / (1024.0 * 1024.0);

std::string isoNow() {
  std::time_t t = std::time(nullptr);
  std::tm local{};
  localtime_r(&t, &local);
  std::ostringstream out;
  out << std::put_time(&local, "%Y-%m-%dT%H:%M:%S");
  return out.str();
}

std::string segmentFileName(int64_t index) {
  std::ostringstream out;
  out << std::setw(6) << std::setfill('0') << index << ".m4s";
  return out.str();
}

std::string periodDirName(size_t index) {
  std::ostringstream out;
  out << 'p' << std::setw(3) << std::setfill('0') << index;
  return out.str();
}

std::string newRecordingId() {
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
  return "rec-" + std::to_string(ms);   // Q-57
}

std::string readOrEmpty(const fs::path& path) { return files::readFile(path).value_or(""); }

}  // namespace

const char* toString(RecState state) {
  switch (state) {
    case RecState::Idle: return "idle";
    case RecState::Recording: return "recording";
    case RecState::Paused: return "paused";
    case RecState::NoSignal: return "no_signal";
  }
  return "?";
}

std::string sanitizeName(const std::string& text) {
  std::string out;
  for (char c : text) {
    if (c == ' ') out += '_';
    else if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') out += c;
  }
  return out.empty() ? "Kanal" : out;
}

std::string defaultRecordingName(const std::string& channelName, std::time_t when) {
  std::tm local{};
  localtime_r(&when, &local);
  std::ostringstream out;
  out << std::put_time(&local, "%Y:%m:%d_%H:%M") << '_' << sanitizeName(channelName);
  return out.str();
}

// ====================================================================== RecordingMeta
int64_t RecordingMeta::totalSegments() const {
  int64_t total = 0;
  for (const auto& p : periods) total += p.count;
  return total;
}

json RecordingMeta::toJson() const {
  json list = json::array();
  for (const auto& p : periods) {
    list.push_back({{"dir", p.dir}, {"kind", p.kind}, {"channel_id", p.channelId}, {"start_index", p.startIndex},
                    {"first_local", p.firstLocal}, {"count", p.count}, {"video_timescale", p.videoTimescale},
                    {"audio_timescale", p.audioTimescale}, {"video_pto", p.videoPto}, {"audio_pto", p.audioPto},
                    {"video_codec", p.videoCodec}, {"audio_codec", p.audioCodec}, {"video_rep", p.repId},
                    {"width", p.width}, {"height", p.height}, {"bandwidth", p.bandwidth}});
  }
  return {{"recording_id", id}, {"name", name}, {"owner", owner}, {"channel", channelName}, {"program", program},
          {"started_at", startedAt}, {"status", status}, {"segment_seconds", 2},
          {"duration_s", totalSegments() * 2}, {"periods", list}};
}

std::optional<RecordingMeta> RecordingMeta::fromJson(const json& j, const fs::path& dir) {
  try {
    RecordingMeta m;
    m.id = j.at("recording_id");
    m.name = j.value("name", dir.filename().string());
    m.owner = j.value("owner", "");
    m.channelName = j.value("channel", "");
    m.program = j.value("program", "Nepoznato");
    m.startedAt = j.value("started_at", "");
    m.status = j.value("status", "done");
    m.dir = dir;
    for (const auto& p : j.at("periods")) {
      RecordingPeriod r;
      r.dir = p.at("dir");
      r.kind = p.value("kind", "channel");
      r.channelId = p.value("channel_id", "");
      r.startIndex = p.value("start_index", 0);
      r.firstLocal = p.value("first_local", 0);
      r.count = p.value("count", 0);
      r.videoTimescale = p.value("video_timescale", 12800);
      r.audioTimescale = p.value("audio_timescale", 48000);
      r.videoPto = p.value("video_pto", 0ULL);
      r.audioPto = p.value("audio_pto", 0ULL);
      r.videoCodec = p.value("video_codec", "avc1.4d4028");
      r.audioCodec = p.value("audio_codec", "mp4a.40.2");
      r.repId = p.value("video_rep", "");
      r.width = p.value("width", 1920);
      r.height = p.value("height", 1080);
      r.bandwidth = p.value("bandwidth", int64_t(4500000));
      m.periods.push_back(r);
    }
    return m;
  } catch (const std::exception& e) {
    LOG_WARN("PVR", "neispravan " << (dir / kMetaFile).string() << ": " << e.what());
    return std::nullopt;
  }
}

// ====================================================================== konstrukcija
PvrControl::PvrControl(const Config& config, SystemCryptoPal& crypto, StoragePal& storage, EventBus& events)
    : config_(config), crypto_(crypto), storage_(storage), events_(events) {
  const auto& dir = config_.signalLostDir;
  slateInitVideo_ = readOrEmpty(dir / "init-video.mp4");
  slateInitAudio_ = readOrEmpty(dir / "init-audio.mp4");
  slateVideo_ = mp4::stripTopLevelBox(readOrEmpty(dir / "video.m4s"), "sidx");
  slateAudio_ = mp4::stripTopLevelBox(readOrEmpty(dir / "audio.m4s"), "sidx");
  if (slateVideo_.empty() || slateAudio_.empty())
    LOG_WARN("PVR", "nema 'SIGNAL LOST' segmenta u " << dir.string() << " — pokrenuti scripts/make_signal_lost.sh");

  std::error_code ec;
  fs::create_directories(config_.recordingsDir, ec);
  writer_ = std::thread(&PvrControl::writerLoop, this);
  slate_ = std::thread(&PvrControl::slateLoop, this);
}

PvrControl::~PvrControl() {
  running_ = false;
  queueCv_.notify_all();
  if (writer_.joinable()) writer_.join();
  if (slate_.joinable()) slate_.join();
}

RecState PvrControl::state() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return state_;
}

std::optional<std::string> PvrControl::activeRecordingId() const {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!active_) return std::nullopt;
  return active_->id;
}

json PvrControl::status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  json j = {{"state", toString(state_)}};
  if (active_) {
    j["recording_id"] = active_->id;
    j["name"] = active_->name;
    j["duration_s"] = active_->totalSegments() * 2;
  }
  return j;
}

bool PvrControl::saveMeta(const RecordingMeta& meta) const {
  return files::atomicWrite(meta.dir / kMetaFile, meta.toJson().dump(2));
}

fs::path PvrControl::uniqueDirectory(const fs::path& parent, const std::string& name) const {
  fs::path candidate = parent / name;
  for (int i = 2; fs::exists(candidate); ++i) candidate = parent / (name + "_" + std::to_string(i));   // Q-59
  return candidate;
}

// ====================================================================== komande snimanja
OpResult PvrControl::start(const std::string& owner, const ChannelInfo& channel, const std::string& program,
                           const std::string& location, const std::string& name) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (state_ != RecState::Idle) return OpResult::error(409, "ALREADY_RECORDING", "Snimanje je već u toku");
  auto dir = storage_.resolveInternalPath(location.empty() ? "recordings" : location);
  if (!dir) return OpResult::error(400, "EXTERNAL_PATH", "Lokacija mora biti na internom skladištu uređaja");
  if (storage_.freeMegabytes(*dir) < config_.minFreeMb)
    return OpResult::error(507, "LOW_SPACE", "Nema dovoljno prostora (potrebno najmanje 500 MB)");

  std::string baseName = name.empty() ? defaultRecordingName(channel.name, std::time(nullptr)) : name;
  RecordingMeta meta;
  meta.id = newRecordingId();
  meta.dir = uniqueDirectory(*dir, baseName);
  meta.name = meta.dir.filename().string();
  meta.owner = owner;
  meta.channelName = channel.name;
  meta.program = program.empty() ? "Nepoznato" : program;
  meta.startedAt = isoNow();
  meta.status = "recording";

  std::error_code ec;
  fs::create_directories(meta.dir, ec);
  if (ec || !crypto_.createKeyTable(meta.id, owner) || !saveMeta(meta))
    return OpResult::error(500, "STORAGE_ERROR", "Snimak nije moguće kreirati");

  active_ = meta;
  state_ = RecState::Recording;
  needNewPeriod_ = true;
  spaceWarned_ = false;
  lastLiveNumber_ = -1;
  nextLocalKeyId_ = -1;
  LOG_INFO("PVR", "snimanje počelo: " << meta.name << " (" << meta.id << ") → " << meta.dir.string());
  events_.publish("REC_STATUS", {{"state", "recording"}, {"recording_id", meta.id}, {"name", meta.name}});
  return OpResult::ok({{"recording_id", meta.id}, {"name", meta.name}});
}

OpResult PvrControl::pause() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (state_ != RecState::Recording && state_ != RecState::NoSignal)
    return OpResult::error(409, "NOT_RECORDING", "Snimanje nije u toku");
  state_ = RecState::Paused;
  events_.publish("REC_STATUS", {{"state", "paused"}, {"recording_id", active_->id}, {"name", active_->name}});
  return OpResult::ok();
}

OpResult PvrControl::resume() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (state_ != RecState::Paused) return OpResult::error(409, "NOT_PAUSED", "Snimanje nije pauzirano");
  state_ = RecState::Recording;
  needNewPeriod_ = true;          // nastavak = novi Period (i novi lokalni ključ za CH4)
  events_.publish("REC_STATUS", {{"state", "recording"}, {"recording_id", active_->id}, {"name", active_->name}});
  return OpResult::ok();
}

OpResult PvrControl::stop(const std::string& reason) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (state_ == RecState::Idle || !active_) return OpResult::error(409, "NOT_RECORDING", "Snimanje nije u toku");
  std::string id = active_->id, name = active_->name;
  std::string location = fs::relative(active_->dir.parent_path(), storage_.dataRoot()).string();
  finishRecording(reason);
  return OpResult::ok({{"recording_id", id}, {"name", name}, {"location", location}});
}

// Poziva se sa zaključanim mutex_.
void PvrControl::finishRecording(const std::string& reason) {
  active_->status = "done";
  saveMeta(*active_);
  std::string location = fs::relative(active_->dir.parent_path(), storage_.dataRoot()).string();
  LOG_INFO("PVR", "snimanje završeno: " << active_->name << " (" << active_->totalSegments() * 2 << " s, razlog: "
                                        << reason << ")");
  events_.publish("REC_STATUS", {{"state", "stopped"}, {"recording_id", active_->id}, {"name", active_->name},
                                 {"location", location}, {"reason", reason},
                                 {"duration_s", active_->totalSegments() * 2}});
  lastStoppedId_ = active_->id;
  active_.reset();
  state_ = RecState::Idle;
}

OpResult PvrControl::save(const std::string& recordingId, const std::string& owner, const std::string& name,
                          const std::string& location) {
  auto meta = findRecording(recordingId);
  if (!meta || meta->owner != owner) return OpResult::error(404, "NOT_FOUND", "Snimak ne postoji");
  if (name.empty() || name.find('/') != std::string::npos)
    return OpResult::error(400, "INVALID_NAME", "Neispravan naziv snimka");
  auto dir = storage_.resolveInternalPath(location.empty() ? "recordings" : location);
  if (!dir) return OpResult::error(400, "EXTERNAL_PATH", "Lokacija mora biti na internom skladištu uređaja");
  fs::path target = *dir / name;
  if (target == meta->dir) return OpResult::ok({{"recording_id", recordingId}, {"name", name}});
  if (fs::exists(target)) return OpResult::error(409, "NAME_EXISTS", "Naziv već postoji");

  std::error_code ec;
  fs::create_directories(*dir, ec);
  fs::rename(meta->dir, target, ec);
  if (ec) {                                    // npr. drugi fajl sistem — kopiraj pa obriši
    fs::copy(meta->dir, target, fs::copy_options::recursive, ec);
    if (ec) return OpResult::error(500, "STORAGE_ERROR", "Premeštanje nije uspelo");
    fs::remove_all(meta->dir, ec);
  }
  meta->dir = target;
  meta->name = name;
  saveMeta(*meta);
  LOG_INFO("PVR", "snimak sačuvan kao " << target.string());
  return OpResult::ok({{"recording_id", recordingId}, {"name", name}});
}

// ====================================================================== prijem segmenata (Producer → pvrQueue)
void PvrControl::onLiveSegment(const LiveSegment& segment) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != RecState::Recording) return;   // pauza / bez snimanja: segment se odbacuje
  }
  std::lock_guard<std::mutex> lock(queueMutex_);
  if (queue_.size() >= kQueueLimit) {
    LOG_WARN("PVR", "pvrQueue pun — odbacuje se najstariji segment");
    queue_.pop_front();
  }
  queue_.push_back(segment);
  queueCv_.notify_one();
}

void PvrControl::onSignalLost() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (state_ == RecState::Recording) {
    state_ = RecState::NoSignal;
    LOG_INFO("PVR", "nema signala — upisuju se 'SIGNAL LOST' segmenti");
  }
}

void PvrControl::onSignalRestored() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (state_ == RecState::NoSignal) {
    state_ = RecState::Recording;
    needNewPeriod_ = true;
    LOG_INFO("PVR", "signal vraćen — nastavak u isti snimak (novi period)");
  }
}

void PvrControl::writerLoop() {
  while (running_) {
    LiveSegment segment;
    {
      std::unique_lock<std::mutex> lock(queueMutex_);
      queueCv_.wait(lock, [this] { return !queue_.empty() || !running_; });
      if (!running_) return;
      segment = std::move(queue_.front());
      queue_.pop_front();
    }
    writeLiveSegment(segment);
  }
}

void PvrControl::slateLoop() {
  auto next = std::chrono::steady_clock::now();
  while (running_) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (std::chrono::steady_clock::now() < next) continue;
    next += std::chrono::seconds(config_.segmentSeconds);
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == RecState::NoSignal && active_) writeSlateSegment();
  }
}

RecordingPeriod& PvrControl::openPeriod(const std::string& kind, const std::string& channelId,
                                         const std::string& initVideo, const std::string& initAudio,
                                         uint64_t videoPto, uint64_t audioPto, const std::string& videoCodec,
                                         const std::string& audioCodec) {
  RecordingPeriod period;
  period.dir = periodDirName(active_->periods.size());
  period.kind = kind;
  period.channelId = channelId;
  period.startIndex = active_->totalSegments();
  period.videoTimescale = mp4::readTimescale(initVideo).value_or(12800);
  period.audioTimescale = mp4::readTimescale(initAudio).value_or(48000);
  period.videoPto = videoPto;
  period.audioPto = audioPto;
  period.videoCodec = videoCodec;
  period.audioCodec = audioCodec;
  fs::path dir = active_->dir / period.dir;
  files::writeDurable(dir / "init-video.mp4", initVideo);
  files::writeDurable(dir / "init-audio.mp4", initAudio);
  active_->periods.push_back(period);
  LOG_INFO("PVR", active_->name << ": novi period " << period.dir << " (" << kind << ", " << channelId << ")");
  return active_->periods.back();
}

void PvrControl::appendSegment(RecordingPeriod& period, const std::string& video, const std::string& audio,
                               const std::string& channelId, const ChannelKey& key) {
  int64_t local = period.firstLocal + period.count;
  fs::path dir = active_->dir / period.dir;
  bool ok = files::writeDurable(dir / "video" / segmentFileName(local), video) &&
            files::writeDurable(dir / "audio" / segmentFileName(local), audio);
  if (!ok) {
    LOG_ERROR("PVR", "upis segmenta nije uspeo");
    return;
  }
  crypto_.recordSegmentKey(active_->id, period.startIndex + period.count, channelId, key);
  period.count++;
  saveMeta(*active_);
}

void PvrControl::writeLiveSegment(const LiveSegment& seg) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (state_ != RecState::Recording || !active_) return;

  RecordingPeriod* period = active_->periods.empty() ? nullptr : &active_->periods.back();
  bool newPeriod = needNewPeriod_ || !period || period->kind != "channel" || period->channelId != seg.channelId ||
                   seg.number != lastLiveNumber_ + 1 || period->repId != seg.videoRepId;   // + promena kvaliteta
  if (newPeriod) {
    uint64_t ptoV = mp4::readBaseMediaDecodeTime(seg.plainVideo).value_or(0);
    uint64_t ptoA = mp4::readBaseMediaDecodeTime(seg.plainAudio).value_or(0);
    period = &openPeriod("channel", seg.channelId, *seg.initVideo, *seg.initAudio, ptoV, ptoA, seg.videoCodec,
                         seg.audioCodec);
    period->repId = seg.videoRepId;
    period->width = seg.videoWidth;
    period->height = seg.videoHeight;
    period->bandwidth = seg.videoBandwidth;
    needNewPeriod_ = false;
    if (!seg.channelEncrypted) {
      localKey_ = ChannelKey::random(nextLocalKeyId_--);   // Q-114: novi ključ po neprekidnom bloku
      LOG_INFO("PVR", "nekriptovan kanal " << seg.channelId << " — lokalni ključ key_id " << localKey_.keyId);
    }
  }
  lastChannelId_ = seg.channelId;
  lastLiveNumber_ = seg.number;

  if (seg.channelEncrypted) {
    appendSegment(*period, seg.encryptedVideo, seg.encryptedAudio, seg.channelId, seg.key);
  } else {
    std::string video = seg.plainVideo, audio = seg.plainAudio;   // nikad nezaštićeno na disk (NFR-06)
    SystemCryptoPal::xorInPlace(video, localKey_);
    SystemCryptoPal::xorInPlace(audio, localKey_);
    appendSegment(*period, video, audio, seg.channelId, localKey_);
  }

  int64_t freeMb = storage_.freeMegabytes(active_->dir);
  if (freeMb < config_.minFreeMb) {                                         // REQ-24
    events_.publish("REC_DISK_LOW", {{"free_mb", freeMb}});
    finishRecording("disk_low");
    return;
  }
  // Rano upozorenje (Q-135): oprezna procena preostalog snimanja (isto kao „Slobodna memorija ~min” u
  // Podešavanjima, računato za 1080p) pala je ispod praga — jednom po snimku.
  int64_t freeMinutes = int64_t(double(freeMb - config_.minFreeMb) / kMegabytesPerMinute);
  if (!spaceWarned_ && freeMinutes < config_.warnFreeMinutes) {
    spaceWarned_ = true;
    LOG_WARN("PVR", "malo prostora: još oko " << freeMinutes << " min snimanja (" << freeMb << " MB)");
    events_.publish("REC_SPACE_LOW", {{"free_mb", freeMb}, {"free_minutes", freeMinutes}});
  }
}

void PvrControl::writeSlateSegment() {
  if (slateVideo_.empty()) return;
  RecordingPeriod* period = active_->periods.empty() ? nullptr : &active_->periods.back();
  if (!period || period->kind != "signal_lost") {
    period = &openPeriod("signal_lost", lastChannelId_, slateInitVideo_, slateInitAudio_, 0, 0, "avc1.4d4028",
                         "mp4a.40.2");
  }
  int64_t j = period->count;
  std::string video = slateVideo_, audio = slateAudio_;
  mp4::writeBaseMediaDecodeTime(video, uint64_t(j) * config_.segmentSeconds * period->videoTimescale);
  mp4::writeBaseMediaDecodeTime(audio, uint64_t(j) * config_.segmentSeconds * period->audioTimescale);
  mp4::writeSequenceNumber(video, uint32_t(j + 1));
  mp4::writeSequenceNumber(audio, uint32_t(j + 1));
  appendSegment(*period, video, audio, lastChannelId_, ChannelKey::zero());   // key_id 0, nulti ključ (Q-124)
  needNewPeriod_ = true;
}

// ====================================================================== biblioteka snimaka
std::vector<RecordingMeta> PvrControl::scanRecordings() const {
  std::vector<RecordingMeta> result;
  std::error_code ec;
  fs::path sysMem = config_.sysMemKeysDir.parent_path();
  for (auto it = fs::recursive_directory_iterator(storage_.dataRoot(), ec);
       !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    bool isPeriodDir = it->path().filename().string().rfind('p', 0) == 0 &&
                       fs::exists(it->path().parent_path() / kMetaFile);
    bool skip = it->path() == sysMem || it->path().filename() == "state" || it->path().filename() == "logs" ||
                isPeriodDir;
    if (it->is_directory(ec) && skip) {
      it.disable_recursion_pending();   // ne ulazimo u sistemsku memoriju, stanje ni u periode
      continue;
    }
    if (it->path().filename() == kMetaFile) {
      if (auto text = files::readFile(it->path())) {
        try {
          if (auto meta = RecordingMeta::fromJson(json::parse(*text), it->path().parent_path()))
            result.push_back(*meta);
        } catch (...) {
        }
      }
    }
  }
  return result;
}

std::optional<RecordingMeta> PvrControl::findRecording(const std::string& recordingId) const {
  for (auto& meta : scanRecordings())
    if (meta.id == recordingId) return meta;
  return std::nullopt;
}

json PvrControl::list(const std::string& owner) const {
  auto all = scanRecordings();
  std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.startedAt > b.startedAt; });
  json out = json::array();
  for (const auto& m : all) {
    if (m.owner != owner) continue;   // izolacija po korisniku (REQ-28, NFR-08)
    out.push_back({{"recording_id", m.id}, {"name", m.name}, {"channel", m.channelName}, {"program", m.program},
                   {"start", m.startedAt}, {"duration_s", m.totalSegments() * 2},
                   {"status", m.status == "recording" ? "Snima se" : "Enkriptovano"},
                   {"active", m.status == "recording"},
                   {"location", fs::relative(m.dir.parent_path(), storage_.dataRoot()).string()}});
  }
  return out;
}

json PvrControl::storageStats(const std::string& owner) const {
  int64_t freeMb = storage_.freeMegabytes(config_.recordingsDir);
  uint64_t own = 0, others = 0;
  for (const auto& m : scanRecordings()) (m.owner == owner ? own : others) += StoragePal::directorySize(m.dir);
  auto mb = [](uint64_t bytes) { return int64_t(bytes / (1024 * 1024)); };
  return {{"free_mb", freeMb},
          {"free_minutes", int64_t(std::max<int64_t>(0, freeMb - config_.minFreeMb) / kMegabytesPerMinute)},
          {"used_total_mb", mb(own + others)},
          {"used_own_mb", mb(own)},
          {"used_others_mb", mb(others)}};
}

OpResult PvrControl::copy(const std::string& recordingId, const std::string& owner, const std::string& name,
                          const std::string& location) {
  auto meta = findRecording(recordingId);
  if (!meta || meta->owner != owner) return OpResult::error(404, "NOT_FOUND", "Snimak ne postoji");
  if (meta->status == "recording") return OpResult::error(409, "RECORDING_ACTIVE", "Snimak se trenutno snima");
  auto dir = storage_.resolveInternalPath(location.empty() ? "recordings" : location);
  if (!dir) return OpResult::error(400, "EXTERNAL_PATH", "Kopiranje je dozvoljeno samo na interno skladište uređaja");
  std::string targetName = name.empty() ? meta->name + "_kopija" : name;
  fs::path target = name.empty() ? uniqueDirectory(*dir, targetName) : *dir / targetName;
  if (fs::exists(target)) return OpResult::error(409, "NAME_EXISTS", "Naziv već postoji");
  int64_t needMb = int64_t(StoragePal::directorySize(meta->dir) / (1024 * 1024)) + config_.minFreeMb;
  if (storage_.freeMegabytes(*dir) < needMb) return OpResult::error(507, "LOW_SPACE", "Nema dovoljno prostora");

  std::error_code ec;
  fs::create_directories(*dir, ec);
  fs::copy(meta->dir, target, fs::copy_options::recursive, ec);
  if (ec) return OpResult::error(500, "STORAGE_ERROR", "Kopiranje nije uspelo");
  RecordingMeta copy = *meta;
  copy.id = newRecordingId();
  copy.name = target.filename().string();
  copy.dir = target;
  saveMeta(copy);
  if (!crypto_.cloneKeyTable(meta->id, copy.id)) LOG_WARN("PVR", "tabela ključeva nije klonirana za " << copy.id);
  LOG_INFO("PVR", "kopija " << meta->name << " → " << target.string());
  return OpResult::ok({{"recording_id", copy.id}, {"name", copy.name}});
}

OpResult PvrControl::cut(const std::string& recordingId, const std::string& owner, const std::string& side,
                         double seconds) {
  auto meta = findRecording(recordingId);
  if (!meta || meta->owner != owner) return OpResult::error(404, "NOT_FOUND", "Snimak ne postoji");
  if (meta->status == "recording") return OpResult::error(409, "RECORDING_ACTIVE", "Snimak se trenutno snima");
  int64_t total = meta->totalSegments();
  if (seconds <= 0 || seconds >= total * 2.0 || (side != "start" && side != "end"))
    return OpResult::error(400, "INVALID_CUT", "Neispravno trajanje za skraćivanje");
  int64_t remove = std::clamp<int64_t>(std::llround(seconds / 2.0), 1, total - 1);   // Q-69: granica segmenta

  std::error_code ec;
  int64_t remaining = remove;
  auto deleteFiles = [&](const RecordingPeriod& p, int64_t fromLocal, int64_t n) {
    for (int64_t i = 0; i < n; ++i) {
      fs::remove(meta->dir / p.dir / "video" / segmentFileName(fromLocal + i), ec);
      fs::remove(meta->dir / p.dir / "audio" / segmentFileName(fromLocal + i), ec);
    }
  };
  auto& periods = meta->periods;
  if (side == "start") {
    while (remaining > 0 && !periods.empty()) {
      auto& p = periods.front();
      int64_t n = std::min(remaining, p.count);
      deleteFiles(p, p.firstLocal, n);
      p.firstLocal += n;
      p.count -= n;
      p.videoPto += uint64_t(n) * 2 * p.videoTimescale;
      p.audioPto += uint64_t(n) * 2 * p.audioTimescale;
      remaining -= n;
      if (p.count == 0) {
        fs::remove_all(meta->dir / p.dir, ec);
        periods.erase(periods.begin());
      }
    }
  } else {
    while (remaining > 0 && !periods.empty()) {
      auto& p = periods.back();
      int64_t n = std::min(remaining, p.count);
      deleteFiles(p, p.firstLocal + p.count - n, n);
      p.count -= n;
      remaining -= n;
      if (p.count == 0) {
        fs::remove_all(meta->dir / p.dir, ec);
        periods.pop_back();
      }
    }
  }
  int64_t index = 0;
  for (auto& p : periods) {
    p.startIndex = index;
    index += p.count;
  }
  int64_t newTotal = index;

  // Tabela ključeva: reindeksiranje (TR-SW-22).
  if (auto table = crypto_.loadKeyTable(recordingId)) {
    std::vector<KeyEntry> kept;
    for (auto e : table->entries) {
      if (side == "start") {
        e.segmentStart -= remove;
        e.segmentEnd -= remove;
      }
      if (e.segmentEnd < 0 || e.segmentStart >= newTotal) continue;
      e.segmentStart = std::max<int64_t>(e.segmentStart, 0);
      e.segmentEnd = std::min<int64_t>(e.segmentEnd, newTotal - 1);
      kept.push_back(e);
    }
    table->entries = kept;
    crypto_.saveKeyTable(*table);
  }
  saveMeta(*meta);
  LOG_INFO("PVR", "cut " << meta->name << ": " << side << " -" << remove * 2 << " s → " << newTotal * 2 << " s");
  return OpResult::ok({{"recording_id", recordingId}, {"new_duration_s", newTotal * 2}, {"removed_s", remove * 2}});
}

OpResult PvrControl::remove(const std::string& recordingId, const std::string& owner) {
  auto meta = findRecording(recordingId);
  if (!meta || meta->owner != owner) return OpResult::error(404, "NOT_FOUND", "Snimak ne postoji");
  if (meta->status == "recording") return OpResult::error(409, "RECORDING_ACTIVE", "Snimak se trenutno snima");
  std::error_code ec;
  fs::remove_all(meta->dir, ec);
  crypto_.deleteKeyTable(recordingId);
  LOG_INFO("PVR", "obrisan snimak " << meta->name);
  return OpResult::ok();
}

// ====================================================================== reprodukcija
OpResult PvrControl::openPlayback(const std::string& recordingId, const std::string& owner) {
  auto meta = findRecording(recordingId);
  if (!meta || meta->owner != owner) return OpResult::error(404, "NOT_FOUND", "Snimak ne postoji");
  if (meta->status == "recording") return OpResult::error(409, "RECORDING_ACTIVE", "Snimak se trenutno snima");
  {
    std::lock_guard<std::mutex> lock(playbackMutex_);
    keyErrorReportedFor_.clear();
  }
  std::string url = "http://" + config_.bind + ":" + std::to_string(config_.mediaPort) + "/media/playback/" +
                    recordingId + "/manifest.mpd";
  return OpResult::ok({{"manifest", url}, {"duration_s", meta->totalSegments() * 2}, {"name", meta->name}});
}

std::optional<std::string> PvrControl::playbackManifest(const std::string& recordingId) const {
  auto meta = findRecording(recordingId);
  if (!meta) return std::nullopt;
  int64_t seconds = meta->totalSegments() * 2;
  std::ostringstream x;
  x << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
    << "<MPD xmlns=\"urn:mpeg:dash:schema:mpd:2011\" profiles=\"urn:mpeg:dash:profile:isoff-live:2011\" "
    << "type=\"static\" minBufferTime=\"PT2S\" mediaPresentationDuration=\"PT" << seconds << "S\">\n";
  int64_t periodStart = 0;
  for (const auto& p : meta->periods) {
    if (p.count == 0) continue;
    auto adaptation = [&](const char* type, const char* track, uint32_t timescale, uint64_t pto,
                          const std::string& codec) {
      x << "    <AdaptationSet contentType=\"" << type << "\" mimeType=\"" << type << "/mp4\" "
        << "segmentAlignment=\"true\" startWithSAP=\"1\">\n"
        << "      <SegmentTemplate timescale=\"" << timescale << "\" duration=\"" << timescale * 2
        << "\" startNumber=\"" << p.firstLocal << "\" presentationTimeOffset=\"" << pto << "\" initialization=\""
        << p.dir << "/init-" << track << ".mp4\" media=\"" << p.dir << "/" << track << "/$Number%06d$.m4s\"/>\n";
      if (std::string(type) == "video") {
        x << "      <Representation id=\"video\" codecs=\"" << codec
          << "\" width=\"" << p.width << "\" height=\"" << p.height << "\" frameRate=\"25\" bandwidth=\""
          << p.bandwidth << "\"/>\n";
      } else {
        x << "      <Representation id=\"audio\" codecs=\"" << codec
          << "\" audioSamplingRate=\"48000\" bandwidth=\"128000\">\n"
          << "        <AudioChannelConfiguration schemeIdUri=\"urn:mpeg:dash:23003:3:audio_channel_configuration:2011\" "
             "value=\"2\"/>\n"
          << "      </Representation>\n";
      }
      x << "    </AdaptationSet>\n";
    };
    x << "  <Period id=\"" << p.dir << "\" start=\"PT" << periodStart << "S\" duration=\"PT" << p.count * 2 << "S\">\n";
    adaptation("video", "video", p.videoTimescale, p.videoPto, p.videoCodec);
    adaptation("audio", "audio", p.audioTimescale, p.audioPto, p.audioCodec);
    x << "  </Period>\n";
    periodStart += p.count * 2;
  }
  x << "</MPD>\n";
  return x.str();
}

std::optional<std::string> PvrControl::playbackInit(const std::string& recordingId, const std::string& period,
                                                    const std::string& track) const {
  auto meta = findRecording(recordingId);
  if (!meta) return std::nullopt;
  return files::readFile(meta->dir / period / ("init-" + track + ".mp4"));
}

std::pair<int, std::string> PvrControl::playbackSegment(const std::string& recordingId, const std::string& period,
                                                        const std::string& track, int64_t localIndex) {
  auto meta = findRecording(recordingId);
  if (!meta) return {404, ""};
  const RecordingPeriod* p = nullptr;
  for (const auto& candidate : meta->periods)
    if (candidate.dir == period) p = &candidate;
  if (!p || localIndex < p->firstLocal || localIndex >= p->firstLocal + p->count) return {404, ""};

  auto data = files::readFile(meta->dir / p->dir / track / segmentFileName(localIndex));
  if (!data) return {404, ""};
  int64_t globalIndex = p->startIndex + (localIndex - p->firstLocal);
  auto status = crypto_.decryptRecordingSegment(recordingId, globalIndex, *data);   // sistemska funkcija
  if (status != DecryptStatus::Ok) {
    std::lock_guard<std::mutex> lock(playbackMutex_);
    if (keyErrorReportedFor_ != recordingId) {
      keyErrorReportedFor_ = recordingId;
      LOG_WARN("PVR", "reprodukcija " << recordingId << ": " << toString(status) << " (segment " << globalIndex << ")");
      events_.publish("KEY_ERROR", {{"recording_id", recordingId}, {"code", toString(status)}});
    }
    return {403, ""};
  }
  return {200, std::move(*data)};
}

}  // namespace o03
