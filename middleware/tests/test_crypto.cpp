// Jedinični testovi: XOR-128 i tabele ključeva (TR-SW-06, -11, -13, -16, -17; TC-31).
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

#include "pal/system_crypto_pal.h"

using namespace o03;
namespace fs = std::filesystem;

namespace {

std::string box(const std::string& type, const std::string& payload) {
  uint32_t size = uint32_t(8 + payload.size());
  std::string out;
  for (int i = 3; i >= 0; --i) out += char((size >> (8 * i)) & 0xFF);
  return out + type + payload;
}

std::string plainSegment() {
  return box("styp", "msdh") + box("moof", box("mfhd", std::string(8, '\0'))) + box("mdat", std::string(64, 'A'));
}

class CryptoTest : public ::testing::Test {
 protected:
  void SetUp() override {
    dir = fs::temp_directory_path() / ("o03_crypto_" + std::to_string(::getpid()));
    fs::remove_all(dir);
    crypto = std::make_unique<SystemCryptoPal>(dir);
  }
  void TearDown() override { fs::remove_all(dir); }
  fs::path dir;
  std::unique_ptr<SystemCryptoPal> crypto;
};

}  // namespace

TEST(ChannelKeyTest, HexRoundTrip) {
  auto key = ChannelKey::fromHex(17, "00112233445566778899aabbccddeeff");
  ASSERT_TRUE(key);
  EXPECT_EQ(key->hex(), "00112233445566778899aabbccddeeff");
  EXPECT_FALSE(ChannelKey::fromHex(1, "abc"));
}

TEST_F(CryptoTest, XorRoundTripAndWrongKeyDetection) {
  auto key = *ChannelKey::fromHex(5, "0f1e2d3c4b5a69788796a5b4c3d2e1f0");
  std::string encrypted = plainSegment();
  SystemCryptoPal::xorInPlace(encrypted, key);
  EXPECT_NE(encrypted, plainSegment());
  EXPECT_EQ(crypto->decryptLive(encrypted, key).value(), plainSegment());      // ispravan ključ

  auto wrong = *ChannelKey::fromHex(5, "ffffffffffffffffffffffffffffffff");
  EXPECT_FALSE(crypto->decryptLive(encrypted, wrong).has_value());             // pogrešan ključ → "No Signal"
}

TEST_F(CryptoTest, KeyTableExtendsAndSplitsEntries) {
  auto k1 = ChannelKey::random(1), k2 = ChannelKey::random(2);
  ASSERT_TRUE(crypto->createKeyTable("rec-1", "user_a"));
  for (int i = 0; i < 3; ++i) crypto->recordSegmentKey("rec-1", i, "ch1", k1);
  for (int i = 3; i < 5; ++i) crypto->recordSegmentKey("rec-1", i, "ch1", k2);
  crypto->recordSegmentKey("rec-1", 5, "ch1", ChannelKey::zero());           // "SIGNAL LOST"
  auto table = crypto->loadKeyTable("rec-1");
  ASSERT_TRUE(table);
  ASSERT_EQ(table->entries.size(), 3u);
  EXPECT_EQ(table->entries[0].segmentStart, 0);
  EXPECT_EQ(table->entries[0].segmentEnd, 2);
  EXPECT_EQ(table->entries[1].key.keyId, 2);
  EXPECT_EQ(table->entries[2].key.keyId, 0);
}

TEST_F(CryptoTest, RecordingDecryptStatuses) {
  auto key = ChannelKey::random(3);
  crypto->createKeyTable("rec-2", "user_a");
  crypto->recordSegmentKey("rec-2", 0, "ch1", key);
  std::string data = plainSegment();
  SystemCryptoPal::xorInPlace(data, key);

  std::string copy = data;
  EXPECT_EQ(crypto->decryptRecordingSegment("rec-2", 0, copy), DecryptStatus::Ok);
  EXPECT_EQ(copy, plainSegment());

  copy = data;
  EXPECT_EQ(crypto->decryptRecordingSegment("rec-2", 7, copy), DecryptStatus::KeyMissing);   // segment van tabele

  KeyTable broken = *crypto->loadKeyTable("rec-2");
  broken.entries[0].key = ChannelKey::random(3);                                            // "corrupt"
  crypto->saveKeyTable(broken);
  copy = data;
  EXPECT_EQ(crypto->decryptRecordingSegment("rec-2", 0, copy), DecryptStatus::KeyInvalid);

  crypto->deleteKeyTable("rec-2");                                                          // "missing"
  copy = data;
  EXPECT_EQ(crypto->decryptRecordingSegment("rec-2", 0, copy), DecryptStatus::KeyMissing);
}
