#include <gtest/gtest.h>

#include "jolteon/metrics/decoupling.h"

#include "metrics/samples.h"

using jolteon::metrics::aerobic_decoupling_percent;
using jolteon::test::activity_of;
using jolteon::test::pause_between;

TEST(AerobicDecoupling, ComparesSpeedPerHeartBeatInEachHalf)
{
    const auto activity = activity_of({{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 140},
                                       {.at_s = 100, .distance_m = 300.0, .heart_rate_bpm = 150},
                                       {.at_s = 200, .distance_m = 580.0, .heart_rate_bpm = 160}});
    const double first = 3.0 / 150.0;
    const double second = 2.8 / 160.0;
    EXPECT_DOUBLE_EQ(aerobic_decoupling_percent(activity).value_or(0.0),
                     (first - second) / first * 100.0);
}

TEST(AerobicDecoupling, SplitsTheIntervalThatHoldsTheMiddle)
{
    const auto activity = activity_of({{.at_s = 0, .distance_m = 0.0},
                                       {.at_s = 60, .distance_m = 180.0, .heart_rate_bpm = 140},
                                       {.at_s = 200, .distance_m = 600.0, .heart_rate_bpm = 150}});
    const double first_bpm = ((140.0 * 60.0) + (150.0 * 40.0)) / 100.0;
    EXPECT_NEAR(aerobic_decoupling_percent(activity).value_or(0.0),
                (1.0 - (first_bpm / 150.0)) * 100.0, 1e-9);
}

TEST(AerobicDecoupling, FindsTheMiddleOfTheActiveTime)
{
    const auto activity = activity_of({{.at_s = 0, .distance_m = 0.0},
                                       {.at_s = 100, .distance_m = 300.0, .heart_rate_bpm = 150},
                                       {.at_s = 400, .distance_m = 300.0, .heart_rate_bpm = 90},
                                       {.at_s = 500, .distance_m = 600.0, .heart_rate_bpm = 150}},
                                      {pause_between(100, 400)});
    EXPECT_DOUBLE_EQ(aerobic_decoupling_percent(activity).value_or(1.0), 0.0);
}

TEST(AerobicDecoupling, HasNoValueWithoutHeartRateOrDistance)
{
    EXPECT_FALSE(aerobic_decoupling_percent(activity_of({{.at_s = 0, .distance_m = 0.0},
                                                         {.at_s = 100, .distance_m = 300.0}}))
                     .has_value());
    EXPECT_FALSE(aerobic_decoupling_percent(activity_of({{.at_s = 0, .heart_rate_bpm = 120},
                                                         {.at_s = 100, .heart_rate_bpm = 130}}))
                     .has_value());
    EXPECT_FALSE(
        aerobic_decoupling_percent(activity_of({{.at_s = 0, .distance_m = 0.0}})).has_value());
}
