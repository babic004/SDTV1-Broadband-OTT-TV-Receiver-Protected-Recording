// I_SystemCryptoPAL — simulirani sistemski kripto modul (TR-SW-06, -11, -13, -16, -17; interfaces.md Sek. 2.2, 6).
//
//  * XOR-128: out[i] = in[i] XOR key[i mod 16], od bajta 0 u svakom segmentu.
//  * Tabele ključeva snimaka (<sys_mem>/keys/<recording_id>.keys.json) čita i piše ISKLJUČIVO ovaj modul.
//  * "Sistemska funkcija za dekriptovanje" snimka: decryptRecordingSegment().
#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace o03 {

namespace fs = std::filesystem;

struct ChannelKey {
  int32_t keyId = 0;                    // > 0 head-end, 0 nekriptovano, < 0 lokalni PVR ključ (Q-114)
  std::array<uint8_t, 16> bytes{};

  std::string hex() const;
  static std::optional<ChannelKey> fromHex(int32_t keyId, const std::string& hex);
  static ChannelKey zero();                         // key_id 0, nulti ključ ("SIGNAL LOST", Q-124)
  static ChannelKey random(int32_t keyId);          // lokalni ključ za snimanje CH4
};

struct KeyEntry {
  int64_t segmentStart = 0;   // indeksi segmenata unutar snimka (isti za video i audio)
  int64_t segmentEnd = 0;
  std::string channelId;
  ChannelKey key;
};

struct KeyTable {
  std::string recordingId;
  std::string owner;
  std::vector<KeyEntry> entries;
};

enum class DecryptStatus { Ok, KeyMissing, KeyInvalid };
const char* toString(DecryptStatus status);   // "OK", "ERR_KEY_MISSING", "ERR_KEY_INVALID"

class SystemCryptoPal {
 public:
  explicit SystemCryptoPal(fs::path keysDir);

  static void xorInPlace(std::string& data, const ChannelKey& key);

  // Live: dešifruje kopiju i proverava ISO BMFF potpis. Vraća nullopt ako ključ ne odgovara (TR-SW-07).
  std::optional<std::string> decryptLive(const std::string& encrypted, const ChannelKey& key) const;

  // ---- tabele ključeva (pozivaju ih PVR Control i reprodukcija)
  bool createKeyTable(const std::string& recordingId, const std::string& owner);
  // Proširuje poslednji unos ako je isti kanal i ključ i segment je neposredno sledeći, inače dodaje novi.
  bool recordSegmentKey(const std::string& recordingId, int64_t segmentIndex, const std::string& channelId,
                        const ChannelKey& key);
  std::optional<KeyTable> loadKeyTable(const std::string& recordingId) const;
  bool saveKeyTable(const KeyTable& table);
  bool cloneKeyTable(const std::string& fromId, const std::string& toId);
  void deleteKeyTable(const std::string& recordingId);

  // Sistemska funkcija za dekriptovanje snimka (TR-SW-16, -17). Menja 'data' na mestu.
  DecryptStatus decryptRecordingSegment(const std::string& recordingId, int64_t segmentIndex, std::string& data) const;

  fs::path tablePath(const std::string& recordingId) const;

 private:
  fs::path keysDir_;
  mutable std::mutex mutex_;
  // Keš tabele aktivnog snimka, da se fajl ne čita pri svakom segmentu.
  mutable std::optional<KeyTable> cached_;
};

}  // namespace o03
