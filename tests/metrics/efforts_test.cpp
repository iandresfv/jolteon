#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/efforts.h"
#include "jolteon/metrics/window.h"

#include "metrics/samples.h"

using jolteon::metrics::best_effort_s;
using jolteon::metrics::best_efforts;
using jolteon::metrics::best_window;
using jolteon::metrics::CurvePoint;
using jolteon::metrics::peak_averages;
using jolteon::metrics::peak_heart_rate_bpm;
using jolteon::metrics::peak_power_w;
using jolteon::test::activity_of;
using jolteon::test::pause_between;

namespace
{
    jolteon::activity::Activity four_hundreds()
    {
        return activity_of({{.at_s = 0, .distance_m = 0.0},
                            {.at_s = 100, .distance_m = 400.0},
                            {.at_s = 200, .distance_m = 900.0},
                            {.at_s = 300, .distance_m = 1200.0}});
    }

    jolteon::activity::Activity heart_rate_steps()
    {
        return activity_of({{.at_s = 0, .heart_rate_bpm = 100},
                            {.at_s = 60, .heart_rate_bpm = 120},
                            {.at_s = 120, .heart_rate_bpm = 180},
                            {.at_s = 180, .heart_rate_bpm = 120}});
    }
}

TEST(BestWindow, InterpolatesTheValueAtTheEndOfEachWindow)
{
    const std::vector<CurvePoint> curve{
        {.along = 0.0, .value = 0.0}, {.along = 10.0, .value = 5.0}, {.along = 20.0, .value = 7.0}};
    EXPECT_DOUBLE_EQ(best_window(curve, 15.0, std::less{}).value_or(0.0), 6.0);
    EXPECT_DOUBLE_EQ(best_window(curve, 10.0, std::less{}).value_or(0.0), 2.0);
    EXPECT_DOUBLE_EQ(best_window(curve, 10.0, std::greater{}).value_or(0.0), 5.0);
    EXPECT_FALSE(best_window(curve, 25.0, std::less{}).has_value());
    EXPECT_FALSE(best_window(curve, 0.0, std::less{}).has_value());
}

TEST(BestEffort, IsTheShortestActiveTimeOverTheDistance)
{
    const double fastest_400_s = (200.0 - 100.0) * (400.0 / 500.0);
    EXPECT_DOUBLE_EQ(best_effort_s(four_hundreds(), 400.0).value_or(0.0), fastest_400_s);
    const double fastest_1000_s = 200.0 + (100.0 * (100.0 / 300.0));
    EXPECT_DOUBLE_EQ(best_effort_s(four_hundreds(), 1000.0).value_or(0.0), fastest_1000_s);
}

TEST(BestEffort, HasNoResultForADistanceLongerThanTheActivity)
{
    EXPECT_FALSE(best_effort_s(four_hundreds(), 5000.0).has_value());
    const auto efforts = best_efforts(four_hundreds());
    ASSERT_EQ(efforts.size(), 7U);
    EXPECT_EQ(efforts.at(0).distance.name, "400 m");
    EXPECT_TRUE(efforts.at(1).active_s.has_value());
    EXPECT_FALSE(efforts.at(2).active_s.has_value());
}

TEST(BestEffort, LeavesPausesOutOfTheTime)
{
    const auto activity = activity_of({{.at_s = 0, .distance_m = 0.0},
                                       {.at_s = 50, .distance_m = 200.0},
                                       {.at_s = 110, .distance_m = 200.0},
                                       {.at_s = 160, .distance_m = 400.0}},
                                      {pause_between(50, 110)});
    EXPECT_DOUBLE_EQ(best_effort_s(activity, 400.0).value_or(0.0), 100.0);
}

TEST(PeakAverage, IsTheHighestTimeWeightedMeanOverTheWindow)
{
    EXPECT_DOUBLE_EQ(peak_heart_rate_bpm(heart_rate_steps(), 60.0).value_or(0.0), 180.0);
    EXPECT_DOUBLE_EQ(peak_heart_rate_bpm(heart_rate_steps(), 120.0).value_or(0.0),
                     (180.0 + 120.0) / 2.0);
    EXPECT_FALSE(peak_heart_rate_bpm(heart_rate_steps(), 300.0).has_value());
}

TEST(PeakAverage, HasNoValueWithoutTheSensor)
{
    EXPECT_FALSE(peak_power_w(heart_rate_steps(), 60.0).has_value());
    const auto peaks = peak_averages(heart_rate_steps());
    ASSERT_EQ(peaks.size(), 3U);
    EXPECT_DOUBLE_EQ(peaks.at(0).window_s, 60.0);
    EXPECT_DOUBLE_EQ(peaks.at(0).heart_rate_bpm.value_or(0.0), 180.0);
    EXPECT_FALSE(peaks.at(0).power_w.has_value());
    EXPECT_FALSE(peaks.at(1).heart_rate_bpm.has_value());
}

TEST(PeakAverage, ReadsPower)
{
    auto activity = heart_rate_steps();
    const std::vector<std::uint16_t> watts{0, 200, 300, 250};
    for(std::size_t index{0}; index < watts.size(); ++index)
    {
        activity.samples.at(index).power_w = watts.at(index);
    }
    EXPECT_DOUBLE_EQ(peak_power_w(activity, 120.0).value_or(0.0), 275.0);
}
