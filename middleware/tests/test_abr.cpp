// Jedinični testovi: izbor video kvaliteta (adaptive streaming; TR-SW-30, REQ-40, REQ-49; TC-52, TC-53).
#include <gtest/gtest.h>

#include "mw/abr_controller.h"

using namespace o03;

namespace {

// Lestvica kao u headend_config.json (vršni bitrate), od najvišeg ka najnižem.
const std::vector<VideoRep> kLadder = {
    {"v1080", 1920, 1080, 4500000, "avc1.4d4028"},
    {"v720", 1280, 720, 2500000, "avc1.4d401f"},
    {"v540", 960, 540, 1400000, "avc1.4d401f"},
    {"v360", 640, 360, 600000, "avc1.4d401e"},
};
constexpr int64_t kAudio = 128000;
constexpr double kSeg = 2.0;

// Jedan segment preuzet propusnošću `kbps` (video kvaliteta `rep`): bajtovi i trajanje.
void feed(AbrController& abr, int64_t kbps, int64_t bytes = 500000) {
  abr.addSample(bytes, double(bytes) * 8.0 / double(kbps * 1000));
}

}  // namespace

TEST(Abr, StartsAtTopWithoutEstimate) {
  AbrController abr;
  auto d = abr.choose(kLadder, -1, kAudio, -1, kSeg);
  EXPECT_EQ(d.index, 0u);
  EXPECT_EQ(d.reason, AbrController::Reason::Start);
}

TEST(Abr, StartUsesKnownEstimate) {
  AbrController abr;
  for (int i = 0; i < 5; ++i) feed(abr, 2000);                // ≈ 2 Mb/s
  auto d = abr.choose(kLadder, -1, kAudio, -1, kSeg);
  EXPECT_EQ(kLadder[d.index].id, "v540");                      // 1400k + 128k ≤ 2000k × 0,85
}

TEST(Abr, DropsImmediatelyWhenNetworkGetsWorse) {
  AbrController abr;
  for (int i = 0; i < 5; ++i) feed(abr, 50000);               // brza mreža
  EXPECT_EQ(abr.choose(kLadder, 0, kAudio, 0.1, kSeg).reason, AbrController::Reason::None);
  feed(abr, 1500);                                             // naglo pogoršanje (jedan spor segment)
  auto d = abr.choose(kLadder, 0, kAudio, 0.5, kSeg);
  EXPECT_EQ(d.reason, AbrController::Reason::Network);
  EXPECT_EQ(kLadder[d.index].id, "v360");                      // 600k + 128k ≤ 1500k × 0,85
}

TEST(Abr, SlowSegmentForcesOneStepDown) {
  AbrController abr;
  for (int i = 0; i < 5; ++i) feed(abr, 50000);
  auto d = abr.choose(kLadder, 0, kAudio, 1.8, kSeg);          // segment od 2 s preuzet za 1,8 s
  EXPECT_EQ(d.reason, AbrController::Reason::Network);
  EXPECT_EQ(d.index, 1u);
}

TEST(Abr, RecoversCautiouslyOneStepAtATime) {
  AbrController abr;
  for (int i = 0; i < 5; ++i) feed(abr, 50000);
  int current = 3;                                             // sa 360p
  auto d = abr.choose(kLadder, current, kAudio, 0.1, kSeg);
  EXPECT_EQ(d.reason, AbrController::Reason::None);            // 1. stabilan segment
  d = abr.choose(kLadder, current, kAudio, 0.1, kSeg);
  EXPECT_EQ(d.reason, AbrController::Reason::None);            // 2.
  d = abr.choose(kLadder, current, kAudio, 0.1, kSeg);
  EXPECT_EQ(d.reason, AbrController::Reason::Recovered);       // 3. → jedan korak naviše
  EXPECT_EQ(d.index, 2u);
}

TEST(Abr, ManualChoiceIsUpperLimit) {
  AbrController abr;
  for (int i = 0; i < 5; ++i) feed(abr, 50000);
  abr.setCapHeight(720);
  auto d = abr.choose(kLadder, 0, kAudio, 0.1, kSeg);
  EXPECT_EQ(d.reason, AbrController::Reason::Manual);
  EXPECT_EQ(kLadder[d.index].id, "v720");                      // brza mreža, ali najviše 720p
  for (int i = 0; i < 5; ++i) EXPECT_EQ(abr.choose(kLadder, 1, kAudio, 0.1, kSeg).reason, AbrController::Reason::None);
  feed(abr, 1000);                                             // ispod granice važi automatika
  EXPECT_EQ(abr.choose(kLadder, 1, kAudio, 0.5, kSeg).reason, AbrController::Reason::Network);
}

TEST(Abr, BackToAutoRaisesQualityAtOnce) {
  AbrController abr;
  for (int i = 0; i < 5; ++i) feed(abr, 50000);
  abr.setCapHeight(360);
  EXPECT_EQ(abr.choose(kLadder, 0, kAudio, 0.1, kSeg).index, 3u);
  abr.setCapHeight(0);                                         // Auto
  auto d = abr.choose(kLadder, 3, kAudio, 0.1, kSeg);
  EXPECT_EQ(d.reason, AbrController::Reason::Manual);
  EXPECT_EQ(d.index, 0u);
}

TEST(Abr, SingleQualityChannelNeverChanges) {
  AbrController abr;
  std::vector<VideoRep> single = {{"video", 1920, 1080, 4500000, ""}};
  feed(abr, 300);
  abr.setCapHeight(360);
  EXPECT_EQ(abr.choose(single, 0, kAudio, 1.9, kSeg).index, 0u);
}

TEST(Abr, ManualChangeIsReportedEvenAtSameLevel) {
  AbrController abr;
  for (int i = 0; i < 5; ++i) feed(abr, 50000);
  abr.setCapHeight(1080);                                      // gleda se 1080p (Auto) → ručno 1080p
  auto d = abr.choose(kLadder, 0, kAudio, 0.1, kSeg);
  EXPECT_EQ(d.reason, AbrController::Reason::Manual);          // UI mora da skine oznaku „Auto”
  EXPECT_EQ(d.index, 0u);
}

TEST(Abr, FirstTimeoutWithoutAnyBytesStepsDown) {
  AbrController abr;                                           // nema nijednog merenja
  auto d = abr.choose(kLadder, 0, kAudio, 2.5, kSeg);          // 1080p istekao posle 2,5 s, 0 bajtova
  EXPECT_EQ(d.reason, AbrController::Reason::Network);
  EXPECT_EQ(d.index, 1u);
}

TEST(Abr, QualityLabel) { EXPECT_EQ(qualityLabel(720), "720p"); }
