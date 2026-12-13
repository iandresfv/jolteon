#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/metrics/splits.h"

#include "metrics/samples.h"

using jolteon::metrics::elevation_gain;
using jolteon::metrics::splits;
using jolteon::test::activity_of;
using jolteon::test::pause_between;
using jolteon::test::Point;

namespace
{
    std::vector<Point> altitudes(const std::vector<double> & values)
    {
        std::vector<Point> points{};
        std::uint32_t at_s{0};
        for(const double value : values)
        {
            points.push_back(Point{.at_s = at_s, .altitude_m = value});
            at_s += 10;
        }
        return points;
    }
}

TEST(Splits, InterpolatesTheTimeAtEachBoundary)
{
    const auto result = splits(activity_of(
        {{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 100, .altitude_m = 10.0},
         {.at_s = 200, .distance_m = 600.0, .heart_rate_bpm = 120, .altitude_m = 16.0},
         {.at_s = 400, .distance_m = 1200.0, .heart_rate_bpm = 150, .altitude_m = 22.0},
         {.at_s = 500, .distance_m = 1500.0, .heart_rate_bpm = 160, .altitude_m = 19.0}}));
    ASSERT_EQ(result.size(), 2U);

    const double boundary_s = 200.0 + ((400.0 / 600.0) * 200.0);
    EXPECT_EQ(result.at(0).number, 1U);
    EXPECT_DOUBLE_EQ(result.at(0).distance_m, 1000.0);
    EXPECT_DOUBLE_EQ(result.at(0).active_s, boundary_s);
    EXPECT_DOUBLE_EQ(result.at(0).pace_s_per_km.value_or(0.0), boundary_s);
    const double first_bpm = ((120.0 * 200.0) + (150.0 * (boundary_s - 200.0))) / boundary_s;
    EXPECT_DOUBLE_EQ(result.at(0).avg_heart_rate_bpm.value_or(0.0), first_bpm);
    EXPECT_DOUBLE_EQ(result.at(0).elevation_change_m.value_or(0.0), 10.0);

    EXPECT_EQ(result.at(1).number, 2U);
    EXPECT_DOUBLE_EQ(result.at(1).distance_m, 500.0);
    EXPECT_DOUBLE_EQ(result.at(1).active_s, 500.0 - boundary_s);
    const double second_bpm =
        ((150.0 * (400.0 - boundary_s)) + (160.0 * 100.0)) / (500.0 - boundary_s);
    EXPECT_DOUBLE_EQ(result.at(1).avg_heart_rate_bpm.value_or(0.0), second_bpm);
    EXPECT_DOUBLE_EQ(result.at(1).elevation_change_m.value_or(0.0), -1.0);
}

TEST(Splits, LeavesAPauseInsideASplitOutOfItsTime)
{
    const auto result = splits(activity_of({{.at_s = 0, .distance_m = 0.0},
                                            {.at_s = 100, .distance_m = 500.0},
                                            {.at_s = 160, .distance_m = 500.0},
                                            {.at_s = 260, .distance_m = 1000.0},
                                            {.at_s = 270, .distance_m = 1050.0}},
                                           {pause_between(100, 160)}));
    ASSERT_EQ(result.size(), 2U);
    EXPECT_DOUBLE_EQ(result.at(0).active_s, 200.0);
    EXPECT_DOUBLE_EQ(result.at(1).distance_m, 50.0);
    EXPECT_DOUBLE_EQ(result.at(1).active_s, 10.0);
}

TEST(Splits, GivesOnePartialSplitForAnActivityShorterThanOneSplit)
{
    const auto result =
        splits(activity_of({{.at_s = 0, .distance_m = 0.0}, {.at_s = 120, .distance_m = 400.0}}));
    ASSERT_EQ(result.size(), 1U);
    EXPECT_DOUBLE_EQ(result.at(0).distance_m, 400.0);
    EXPECT_DOUBLE_EQ(result.at(0).active_s, 120.0);
    EXPECT_DOUBLE_EQ(result.at(0).pace_s_per_km.value_or(0.0), 300.0);
    EXPECT_FALSE(result.at(0).avg_heart_rate_bpm.has_value());
    EXPECT_FALSE(result.at(0).elevation_change_m.has_value());
}

TEST(Splits, UsesTheRequestedLength)
{
    const auto result = splits(
        activity_of({{.at_s = 0, .distance_m = 0.0}, {.at_s = 100, .distance_m = 500.0}}), 200.0);
    ASSERT_EQ(result.size(), 3U);
    EXPECT_DOUBLE_EQ(result.at(0).active_s, 40.0);
    EXPECT_DOUBLE_EQ(result.at(1).active_s, 40.0);
    EXPECT_DOUBLE_EQ(result.at(2).distance_m, 100.0);
}

TEST(Splits, HasNoneWithoutDistance)
{
    EXPECT_TRUE(splits(activity_of({{.at_s = 0}, {.at_s = 10}})).empty());
    EXPECT_TRUE(
        splits(activity_of({{.at_s = 0, .distance_m = 0.0}, {.at_s = 10, .distance_m = 5.0}}), 0.0)
            .empty());
}

TEST(ElevationGain, CountsAClimbOnceItPassesTheThreshold)
{
    EXPECT_DOUBLE_EQ(elevation_gain(activity_of(altitudes({0.0, 2.0, 3.5, 0.0}))).value_or(-1.0),
                     3.5);
    EXPECT_DOUBLE_EQ(elevation_gain(activity_of(altitudes({0.0, 1.5, 0.0}))).value_or(-1.0), 0.0);
}

TEST(ElevationGain, IgnoresADipSmallerThanTheThreshold)
{
    EXPECT_DOUBLE_EQ(elevation_gain(activity_of(altitudes({0.0, 3.0, 2.5, 5.0}))).value_or(-1.0),
                     5.0);
    EXPECT_DOUBLE_EQ(
        elevation_gain(activity_of(altitudes({0.0, 3.0, 2.5, 5.0})), 0.5).value_or(-1.0), 5.5);
}

TEST(ElevationGain, AddsSeparateClimbs)
{
    EXPECT_DOUBLE_EQ(
        elevation_gain(activity_of(altitudes({10.0, 14.0, 11.0, 9.0, 13.0}))).value_or(-1.0), 8.0);
}

TEST(ElevationGain, HasNoValueWithoutAltitude)
{
    EXPECT_FALSE(elevation_gain(activity_of({{.at_s = 0}, {.at_s = 10}})).has_value());
}
