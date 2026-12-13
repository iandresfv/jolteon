#include <array>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/metrics/zones.h"

#include "metrics/samples.h"

using jolteon::metrics::time_in_zones;
using jolteon::metrics::ZoneTime;
using jolteon::test::activity_of;
using jolteon::test::pause_between;

TEST(TimeInZones, AttributesEachIntervalToTheHeartRateOfItsLaterSample)
{
    constexpr std::array<std::uint8_t, 5> bounds{120, 140, 160, 180, 200};
    const auto activity = activity_of({{.at_s = 0, .heart_rate_bpm = 100},
                                       {.at_s = 10, .heart_rate_bpm = 110},
                                       {.at_s = 15, .heart_rate_bpm = 120},
                                       {.at_s = 25, .heart_rate_bpm = 121},
                                       {.at_s = 45, .heart_rate_bpm = 190},
                                       {.at_s = 50, .heart_rate_bpm = 210},
                                       {.at_s = 60}});
    EXPECT_EQ(time_in_zones(activity, bounds),
              (std::vector<ZoneTime>{{.zone = 1, .upper_bpm = 120, .active_s = 15.0},
                                     {.zone = 2, .upper_bpm = 140, .active_s = 10.0},
                                     {.zone = 3, .upper_bpm = 160, .active_s = 0.0},
                                     {.zone = 4, .upper_bpm = 180, .active_s = 0.0},
                                     {.zone = 5, .upper_bpm = 200, .active_s = 25.0}}));
}

TEST(TimeInZones, LeavesPausesOut)
{
    constexpr std::array<std::uint8_t, 1> bounds{200};
    const auto activity = activity_of({{.at_s = 0, .heart_rate_bpm = 100},
                                       {.at_s = 10, .heart_rate_bpm = 110},
                                       {.at_s = 70, .heart_rate_bpm = 120}},
                                      {pause_between(10, 60)});
    EXPECT_EQ(time_in_zones(activity, bounds),
              (std::vector<ZoneTime>{{.zone = 1, .upper_bpm = 200, .active_s = 20.0}}));
}

TEST(TimeInZones, IsEmptyWithoutBounds)
{
    EXPECT_TRUE(time_in_zones(activity_of({{.at_s = 0, .heart_rate_bpm = 100}}), {}).empty());
}
