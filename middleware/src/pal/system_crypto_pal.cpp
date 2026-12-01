#include "pal/system_crypto_pal.h"

#include <sys/stat.h>

#include <nlohmann/json.hpp>
#include <random>

#include "util/files.h"
#include "util/log.h"
#include "util/mp4.h"

namespace o03 {

using nlohmann::json;

// ---------------------------------------------------------------- ChannelKey
std::string ChannelKey::hex() const {
  static const char* digits = "0123456789abcdef";
  std::string out;
  for (uint8_t b : bytes) {
    out += digits[b >> 4];
    out += digits[b & 0x0F];
  }
  return out;
}

std::optional<ChannelKey> ChannelKey::fromHex(int32_t keyId, const std::string& hex) {
  if (hex.size() != 32) return std::nullopt;
  ChannelKey key;
  key.keyId = keyId;
  for (size_t i = 0; i < 16; ++i) {
    try {
      key.bytes[i] = uint8_t(std::stoi(hex.substr(2 * i, 2), nullptr, 16));
    } catch (...) {
      return std::nullopt;
    }
  }
  return key;
}

ChannelKey ChannelKey::zero() { return ChannelKey{}; }

ChannelKey ChannelKey::random(int32_t keyId) {
  std::random_device device;   // na Linux-u čita /dev/urandom
  ChannelKey key;
  key.keyId = keyId;
  for (auto& b : key.bytes) b = uint8_t(device() & 0xFF);
  return key;
}

const char* toString(DecryptStatus status) {
  switch (status) {
    case DecryptStatus::Ok: return "OK";
    case DecryptStatus::KeyMissing: return "ERR_KEY_MISSING";
    case DecryptStatus::KeyInvalid: return "ERR_KEY_INVALID";
  }
  return "?";
}

// ---------------------------------------------------------------- JSON <-> KeyTable
namespace {

json toJson(const KeyTable& table) {
  json entries = json::array();
  for (const auto& e : table.entries) {
    entries.push_back({{"segment_start", e.segmentStart},
                       {"segment_end", e.segmentEnd},
                       {"channel_id", e.channelId},
                       {"key_id", e.key.keyId},
                       {"key_hex", e.key.hex()}});
  }
  return {{"recording_id", table.recordingId},
          {"owner", table.owner},
          {"algorithm", "XOR-128"},
          {"entries", entries}};
}

std::optional<KeyTable> fromJson(const json& j) {
  KeyTable table;
  table.recordingId = j.at("recording_id").get<std::string>();
  table.owner = j.value("owner", "");
  for (const auto& e : j.at("entries")) {
    auto key = ChannelKey::fromHex(e.at("key_id").get<int32_t>(), e.at("key_hex").get<std::string>());
    if (!key) return std::nullopt;
    table.entries.push_back({e.at("segment_start").get<int64_t>(), e.at("segment_end").get<int64_t>(),
                             e.value("channel_id", ""), *key});
  }
  return table;
}

}  // namespace

// ---------------------------------------------------------------- SystemCryptoPal
SystemCryptoPal::SystemCryptoPal(fs::path keysDir) : keysDir_(std::move(keysDir)) {
  std::error_code ec;
  fs::create_directories(keysDir_, ec);
  ::chmod(keysDir_.c_str(), 0700);   // simulirana zaštićena sistemska memorija
}

void SystemCryptoPal::xorInPlace(std::string& data, const ChannelKey& key) {
  for (size_t i = 0; i < data.size(); ++i) data[i] = char(uint8_t(data[i]) ^ key.bytes[i % 16]);
}

std::optional<std::string> SystemCryptoPal::decryptLive(const std::string& encrypted, const ChannelKey& key) const {
  std::string plain = encrypted;
  xorInPlace(plain, key);
  if (!mp4::looksLikeMediaSegment(plain)) return std::nullopt;
  return plain;
}

fs::path SystemCryptoPal::tablePath(const std::string& recordingId) const {
  return keysDir_ / (recordingId + ".keys.json");
}

bool SystemCryptoPal::createKeyTable(const std::string& recordingId, const std::string& owner) {
  std::lock_guard<std::mutex> lock(mutex_);
  KeyTable table{recordingId, owner, {}};
  cached_ = table;
  return files::atomicWrite(tablePath(recordingId), toJson(table).dump(2), 0600);
}

bool SystemCryptoPal::recordSegmentKey(const std::string& recordingId, int64_t segmentIndex,
                                       const std::string& channelId, const ChannelKey& key) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!cached_ || cached_->recordingId != recordingId) {
    auto text = files::readFile(tablePath(recordingId));
    if (!text) return false;
    cached_ = fromJson(json::parse(*text));
    if (!cached_) return false;
  }
  auto& entries = cached_->entries;
  if (!entries.empty() && entries.back().channelId == channelId && entries.back().key.keyId == key.keyId &&
      entries.back().key.bytes == key.bytes && entries.back().segmentEnd + 1 == segmentIndex) {
    entries.back().segmentEnd = segmentIndex;
  } else {
    entries.push_back({segmentIndex, segmentIndex, channelId, key});
  }
  return files::atomicWrite(tablePath(recordingId), toJson(*cached_).dump(2), 0600);
}

std::optional<KeyTable> SystemCryptoPal::loadKeyTable(const std::string& recordingId) const {
  auto text = files::readFile(tablePath(recordingId));
  if (!text) return std::nullopt;
  try {
    return fromJson(json::parse(*text));
  } catch (const std::exception& e) {
    LOG_WARN("CRYPTO", "neispravna tabela ključeva " << recordingId << ": " << e.what());
    return std::nullopt;
  }
}

bool SystemCryptoPal::saveKeyTable(const KeyTable& table) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (cached_ && cached_->recordingId == table.recordingId) cached_ = table;
  return files::atomicWrite(tablePath(table.recordingId), toJson(table).dump(2), 0600);
}

bool SystemCryptoPal::cloneKeyTable(const std::string& fromId, const std::string& toId) {
  auto table = loadKeyTable(fromId);
  if (!table) return false;
  table->recordingId = toId;
  return saveKeyTable(*table);
}

void SystemCryptoPal::deleteKeyTable(const std::string& recordingId) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (cached_ && cached_->recordingId == recordingId) cached_.reset();
  std::error_code ec;
  fs::remove(tablePath(recordingId), ec);
}

DecryptStatus SystemCryptoPal::decryptRecordingSegment(const std::string& recordingId, int64_t segmentIndex,
                                                       std::string& data) const {
  auto text = files::readFile(tablePath(recordingId));
  if (!text) return DecryptStatus::KeyMissing;
  std::optional<KeyTable> table;
  try {
    table = fromJson(json::parse(*text));
  } catch (...) {
    return DecryptStatus::KeyInvalid;   // oštećen JSON
  }
  if (!table) return DecryptStatus::KeyInvalid;
  for (const auto& entry : table->entries) {
    if (segmentIndex >= entry.segmentStart && segmentIndex <= entry.segmentEnd) {
      std::string plain = data;
      xorInPlace(plain, entry.key);
      if (!mp4::looksLikeMediaSegment(plain)) return DecryptStatus::KeyInvalid;
      data.swap(plain);
      return DecryptStatus::Ok;
    }
  }
  return DecryptStatus::KeyMissing;      // tabela ne pokriva traženi segment
}

}  // namespace o03
