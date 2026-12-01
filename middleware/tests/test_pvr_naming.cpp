// Jedinični testovi: podrazumevani naziv snimka (REQ-21, Q-58) i meta podaci.
#include <gtest/gtest.h>

#include "mw/pvr_control.h"

using namespace o03;

TEST(PvrNaming, DefaultNameFormat) {
  std::tm tm{};
  tm.tm_year = 2026 - 1900;
  tm.tm_mon = 11;
  tm.tm_mday = 3;
  tm.tm_hour = 10;
  tm.tm_min = 15;
  tm.tm_isdst = -1;
  std::time_t when = std::mktime(&tm);
  EXPECT_EQ(defaultRecordingName("Kaltura 1", when), "2026:12:03_10:15_Kaltura_1");
}

TEST(PvrNaming, SanitizeRemovesSpecialCharacters) {
  EXPECT_EQ(sanitizeName("Kanal / Vesti!"), "Kanal__Vesti");
  EXPECT_EQ(sanitizeName("***"), "Kanal");
}

TEST(PvrMeta, JsonRoundTrip) {
  RecordingMeta m;
  m.id = "rec-1";
  m.name = "test";
  m.owner = "user_a";
  m.status = "done";
  RecordingPeriod p;
  p.dir = "p000";
  p.count = 5;
  p.videoPto = 25600;
  m.periods.push_back(p);
  auto back = RecordingMeta::fromJson(m.toJson(), "/tmp/x");
  ASSERT_TRUE(back);
  EXPECT_EQ(back->totalSegments(), 5);
  EXPECT_EQ(back->periods[0].videoPto, 25600u);
  EXPECT_EQ(m.toJson()["duration_s"], 10);
}
