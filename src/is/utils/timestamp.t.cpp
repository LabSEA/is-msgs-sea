#include <chrono>
#include "gtest/gtest.h"
#include "utils.hpp"

namespace {

TEST(TimestampTests, Conversions) {
  using namespace std::chrono;

  auto now = std::chrono::system_clock::now();
  ASSERT_EQ(is::to_system_clock(is::to_timestamp(now)), now);

  auto duration = now - std::chrono::system_clock::now() - std::chrono::seconds(60);
  ASSERT_EQ(is::to_nanoseconds(is::to_duration(duration)), duration_cast<nanoseconds>(duration));
}

TEST(TimestampTests, PreEpochNanosecondsAreNormalized) {
  using namespace std::chrono;
  for (const auto nanos : {-1LL, -999999999LL, -1000000001LL}) {
    auto point = system_clock::time_point{} + nanoseconds(nanos);
    auto timestamp = is::to_timestamp(point);
    EXPECT_GE(timestamp.nanos(), 0);
    EXPECT_LT(timestamp.nanos(), 1000000000);
    EXPECT_EQ(timestamp.seconds() * 1000000000LL + timestamp.nanos(), nanos);
    EXPECT_EQ(is::to_system_clock(timestamp), point);
  }
}

}  // namespace
