#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/totals.h"

#include "metrics/samples.h"

using jolteon::metrics::totals;
using jolteon::test::activity_of;
using jolteon::test::pause_between;

TEST(Totals, AddsDistanceTimeAndTimeWeightedHeartRate)
{
    const auto result =
        totals(activity_of({{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 100},
                            {.at_s = 10, .distance_m = 30.0, .heart_rate_bpm = 120},
                            {.at_s = 30, .distance_m = 90.0, .heart_rate_bpm = 150}}));
    EXPECT_DOUBLE_EQ(result.distance_m.value_or(0.0), 90.0);
    EXPECT_DOUBLE_EQ(result.elapsed_s, 30.0);
    EXPECT_DOUBLE_EQ(result.active_s, 30.0);
    EXPECT_DOUBLE_EQ(result.avg_speed_mps.value_or(0.0), 3.0);
    EXPECT_NEAR(result.pace_s_per_km.value_or(0.0), 1000.0 / 3.0, 1e-9);
    const double expected_bpm = ((120.0 * 10.0) + (150.0 * 20.0)) / 30.0;
    EXPECT_DOUBLE_EQ(result.avg_heart_rate_bpm.value_or(0.0), expected_bpm);
    EXPECT_EQ(result.max_heart_rate_bpm, 150);
}

TEST(Totals, LeavesPausesOutOfTheActiveTime)
{
    const auto result =
        totals(activity_of({{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 100},
                            {.at_s = 10, .distance_m = 40.0, .heart_rate_bpm = 140},
                            {.at_s = 70, .distance_m = 40.0, .heart_rate_bpm = 90},
                            {.at_s = 80, .distance_m = 80.0, .heart_rate_bpm = 150}},
                           {pause_between(10, 70)}));
    EXPECT_DOUBLE_EQ(result.elapsed_s, 80.0);
    EXPECT_DOUBLE_EQ(result.active_s, 20.0);
    EXPECT_DOUBLE_EQ(result.avg_speed_mps.value_or(0.0), 4.0);
    EXPECT_DOUBLE_EQ(result.avg_heart_rate_bpm.value_or(0.0), 145.0);
}

TEST(Totals, HasNoAverageForASingleSample)
{
    const auto result =
        totals(activity_of({{.at_s = 0, .distance_m = 12.0, .heart_rate_bpm = 100}}));
    EXPECT_DOUBLE_EQ(result.distance_m.value_or(-1.0), 0.0);
    EXPECT_DOUBLE_EQ(result.active_s, 0.0);
    EXPECT_FALSE(result.avg_speed_mps.has_value());
    EXPECT_FALSE(result.avg_heart_rate_bpm.has_value());
    EXPECT_EQ(result.max_heart_rate_bpm, 100);
}

TEST(Totals, HasNoHeartRateWithoutAHeartRateSensor)
{
    const auto result =
        totals(activity_of({{.at_s = 0, .distance_m = 0.0}, {.at_s = 10, .distance_m = 25.0}}));
    EXPECT_FALSE(result.avg_heart_rate_bpm.has_value());
    EXPECT_FALSE(result.max_heart_rate_bpm.has_value());
    EXPECT_DOUBLE_EQ(result.avg_speed_mps.value_or(0.0), 2.5);
}

TEST(Totals, IsEmptyForAnActivityWithoutSamples)
{
    const auto result = totals(jolteon::activity::Activity{});
    EXPECT_FALSE(result.distance_m.has_value());
    EXPECT_DOUBLE_EQ(result.active_s, 0.0);
}
