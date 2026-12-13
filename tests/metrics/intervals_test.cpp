#include <vector>

#include <gtest/gtest.h>

#include "jolteon/metrics/intervals.h"

#include "metrics/samples.h"

using jolteon::metrics::active_clock;
using jolteon::metrics::active_intervals;
using jolteon::metrics::Interval;
using jolteon::test::activity_of;
using jolteon::test::pause_between;

TEST(ActiveIntervals, JoinsConsecutiveSamples)
{
    const auto activity = activity_of({{.at_s = 0}, {.at_s = 10}, {.at_s = 25}});
    EXPECT_EQ(active_intervals(activity),
              (std::vector<Interval>{{.from = 0, .to = 1, .start_s = 0.0, .active_s = 10.0},
                                     {.from = 1, .to = 2, .start_s = 10.0, .active_s = 15.0}}));
}

TEST(ActiveIntervals, LeavesOutAnIntervalAPauseCovers)
{
    const auto activity = activity_of({{.at_s = 0}, {.at_s = 10}, {.at_s = 40}, {.at_s = 50}},
                                      {pause_between(10, 40)});
    EXPECT_EQ(active_intervals(activity),
              (std::vector<Interval>{{.from = 0, .to = 1, .start_s = 0.0, .active_s = 10.0},
                                     {.from = 2, .to = 3, .start_s = 10.0, .active_s = 10.0}}));
}

TEST(ActiveIntervals, SubtractsThePartOfAnIntervalAPauseCovers)
{
    const auto activity =
        activity_of({{.at_s = 0}, {.at_s = 10}, {.at_s = 41}}, {pause_between(10, 40)});
    EXPECT_EQ(active_intervals(activity),
              (std::vector<Interval>{{.from = 0, .to = 1, .start_s = 0.0, .active_s = 10.0},
                                     {.from = 1, .to = 2, .start_s = 10.0, .active_s = 1.0}}));
}

TEST(ActiveIntervals, HasNoneForASingleSample)
{
    EXPECT_TRUE(active_intervals(activity_of({{.at_s = 0}})).empty());
}

TEST(ActiveClock, CountsActiveSecondsAtEachSample)
{
    const auto activity = activity_of({{.at_s = 0}, {.at_s = 10}, {.at_s = 40}, {.at_s = 50}},
                                      {pause_between(10, 40)});
    EXPECT_EQ(active_clock(activity), (std::vector{0.0, 10.0, 10.0, 20.0}));
}
