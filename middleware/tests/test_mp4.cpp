// Jedinični testovi: ISO BMFF pomoćne funkcije (TR-SW-17, Q-125).
#include <gtest/gtest.h>

#include "util/mp4.h"

using namespace o03;

namespace {

std::string box(const std::string& type, const std::string& payload) {
  uint32_t size = uint32_t(8 + payload.size());
  std::string out;
  for (int i = 3; i >= 0; --i) out += char((size >> (8 * i)) & 0xFF);
  return out + type + payload;
}

std::string tfdtV1(uint64_t t) {
  std::string payload = std::string("\x01\x00\x00\x00", 4);
  for (int i = 7; i >= 0; --i) payload += char((t >> (8 * i)) & 0xFF);
  return box("tfdt", payload);
}

// styp + moof(mfhd, traf(tfdt)) + mdat — kao segment koji pravi FFmpeg (bez sidx)
std::string sampleSegment(uint64_t tfdt) {
  std::string mfhd = box("mfhd", std::string("\x00\x00\x00\x00\x00\x00\x00\x01", 8));
  return box("styp", "msdh\0\0\0\0msdh") + box("moof", mfhd + box("traf", tfdtV1(tfdt))) +
         box("mdat", std::string(100, '\x42'));
}

}  // namespace

TEST(Mp4, RecognizesMediaSegment) {
  EXPECT_TRUE(mp4::looksLikeMediaSegment(sampleSegment(25600)));
}

TEST(Mp4, RejectsRandomBytes) {
  std::string garbage(500, '\x5a');
  EXPECT_FALSE(mp4::looksLikeMediaSegment(garbage));
  EXPECT_FALSE(mp4::looksLikeMediaSegment(""));
}

TEST(Mp4, ReadsAndWritesTfdt) {
  std::string seg = sampleSegment(25600);
  ASSERT_EQ(mp4::readBaseMediaDecodeTime(seg).value(), 25600u);
  ASSERT_TRUE(mp4::writeBaseMediaDecodeTime(seg, 1408000));
  EXPECT_EQ(mp4::readBaseMediaDecodeTime(seg).value(), 1408000u);
  EXPECT_TRUE(mp4::looksLikeMediaSegment(seg));   // struktura ostaje ispravna
}

TEST(Mp4, StripsSidx) {
  std::string withSidx = box("styp", "msdh") + box("sidx", std::string(20, '\0')) +
                         box("moof", box("mfhd", std::string(8, '\0'))) + box("mdat", "x");
  std::string stripped = mp4::stripTopLevelBox(withSidx, "sidx");
  EXPECT_EQ(stripped.find("sidx"), std::string::npos);
  EXPECT_EQ(stripped.size(), withSidx.size() - 28);
}
