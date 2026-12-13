#include <chrono>

#include <gtest/gtest.h>

#include "jolteon/support/fit_time.h"

using jolteon::support::format_duration;
using jolteon::support::format_time;
using jolteon::support::from_fit_local_time;
using jolteon::support::from_fit_time;

namespace
{
    constexpr std::chrono::seconds synthetic_time_of_day{
        std::chrono::hours{11} + std::chrono::minutes{33} + std::chrono::seconds{20}};
}

TEST(FromFitTime, StartsAtTheLastDayOf1989)
{
    const std::chrono::sys_days fit_epoch{std::chrono::year{1989} / std::chrono::December / 31};
    EXPECT_EQ(from_fit_time(0), std::chrono::sys_seconds{fit_epoch});
}

TEST(FromFitTime, AddsTheEpochOffsetToUnixTime)
{
    EXPECT_EQ(from_fit_time(0).time_since_epoch(), std::chrono::seconds{631065600});
}

TEST(FromFitTime, ConvertsASyntheticStartTime)
{
    const std::chrono::sys_days day{std::chrono::year{2024} / std::chrono::November / 8};
    EXPECT_EQ(from_fit_time(1100000000), day + synthetic_time_of_day);
}

TEST(FromFitLocalTime, CountsTheSameSecondsOnTheLocalClock)
{
    const std::chrono::local_days day{std::chrono::year{2024} / std::chrono::November / 8};
    EXPECT_EQ(from_fit_local_time(1100000000), day + synthetic_time_of_day);
}

TEST(FormatTime, PrintsUtcInIsoFormat)
{
    EXPECT_EQ(format_time(from_fit_time(1100000000)), "2024-11-08T11:33:20Z");
    EXPECT_EQ(format_time(from_fit_time(0)), "1989-12-31T00:00:00Z");
}

TEST(FormatDuration, PrintsMinutesAndSecondsUnderAnHour)
{
    EXPECT_EQ(format_duration(0.0), "0:00");
    EXPECT_EQ(format_duration(59.4), "0:59");
    EXPECT_EQ(format_duration(59.6), "1:00");
    EXPECT_EQ(format_duration(292.0), "4:52");
    EXPECT_EQ(format_duration(3599.0), "59:59");
}

TEST(FormatDuration, PrintsHoursFromAnHour)
{
    EXPECT_EQ(format_duration(3600.0), "1:00:00");
    EXPECT_EQ(format_duration(5025.0), "1:23:45");
    EXPECT_EQ(format_duration(36000.0), "10:00:00");
}

TEST(FormatDuration, MarksNegativeDurations)
{
    EXPECT_EQ(format_duration(-65.0), "-1:05");
    EXPECT_EQ(format_duration(-0.2), "0:00");
}
