#include <chrono>
#include <cmath>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/metrics/athlete.h"
#include "jolteon/metrics/training_log.h"

#include "metrics/samples.h"

using jolteon::metrics::Athlete;
using jolteon::metrics::iso_week;
using jolteon::metrics::IsoWeek;
using jolteon::metrics::LoadBalance;
using jolteon::metrics::log_entry;
using jolteon::metrics::LogEntry;
using jolteon::metrics::monday_of;
using jolteon::metrics::training_log;
using jolteon::test::activity_of;

namespace
{
    std::chrono::sys_days day(int year, unsigned month, unsigned day_of_month)
    {
        return std::chrono::sys_days{std::chrono::year{year} / std::chrono::month{month} /
                                     std::chrono::day{day_of_month}};
    }
}

TEST(IsoWeek, PutsTheWeekInTheYearOfItsThursday)
{
    EXPECT_EQ(iso_week(day(2026, 1, 1)), (IsoWeek{.year = 2026, .number = 1}));
    EXPECT_EQ(iso_week(day(2025, 12, 29)), (IsoWeek{.year = 2026, .number = 1}));
    EXPECT_EQ(iso_week(day(2027, 1, 1)), (IsoWeek{.year = 2026, .number = 53}));
    EXPECT_EQ(iso_week(day(2026, 11, 8)), (IsoWeek{.year = 2026, .number = 45}));
    EXPECT_EQ(monday_of(day(2026, 11, 8)), day(2026, 11, 2));
    EXPECT_EQ(monday_of(day(2026, 11, 2)), day(2026, 11, 2));
}

TEST(LogEntry, PlacesTheActivityOnTheWatchsLocalDay)
{
    auto activity = activity_of({{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 125},
                                 {.at_s = 600, .distance_m = 2000.0, .heart_rate_bpm = 125}});
    activity.start_time = activity.samples.front().time;
    const auto utc_day = std::chrono::floor<std::chrono::days>(*activity.start_time);
    const auto hours_into_utc_day = *activity.start_time - utc_day;
    activity.utc_offset = -(hours_into_utc_day + std::chrono::seconds{1});

    const auto found =
        log_entry(activity, Athlete{.max_heart_rate_bpm = 200, .resting_heart_rate_bpm = 50});
    ASSERT_TRUE(found.has_value());
    const LogEntry entry = found.value_or(LogEntry{});
    EXPECT_EQ(entry.day, utc_day - std::chrono::days{1});
    EXPECT_DOUBLE_EQ(entry.distance_m.value_or(0.0), 2000.0);
    EXPECT_DOUBLE_EQ(entry.active_s, 600.0);
    EXPECT_DOUBLE_EQ(entry.load.value_or(0.0), 10.0 * 0.5 * 0.64 * std::exp(1.92 * 0.5));
}

TEST(TrainingLog, AddsUpEachIsoWeekAndKeepsTheEmptyOnes)
{
    const std::vector<LogEntry> entries{
        {.day = day(2026, 11, 8), .distance_m = 10000.0, .active_s = 3000.0, .load = 100.0},
        {.day = day(2026, 11, 2), .distance_m = 5000.0, .active_s = 1500.0, .load = 50.0},
        {.day = day(2026, 11, 17), .distance_m = 8000.0, .active_s = 2400.0, .load = std::nullopt},
    };
    const auto log = training_log(entries);
    ASSERT_EQ(log.weeks.size(), 3U);
    EXPECT_EQ(log.weeks.at(0).week, (IsoWeek{.year = 2026, .number = 45}));
    EXPECT_EQ(log.weeks.at(0).monday, day(2026, 11, 2));
    EXPECT_EQ(log.weeks.at(0).activities, 2U);
    EXPECT_DOUBLE_EQ(log.weeks.at(0).distance_m, 15000.0);
    EXPECT_DOUBLE_EQ(log.weeks.at(0).active_s, 4500.0);
    EXPECT_EQ(log.weeks.at(0).load, 150.0);
    EXPECT_EQ(log.weeks.at(1).activities, 0U);
    EXPECT_FALSE(log.weeks.at(1).load.has_value());
    EXPECT_EQ(log.weeks.at(2).week, (IsoWeek{.year = 2026, .number = 47}));
    EXPECT_FALSE(log.weeks.at(2).load.has_value());
}

TEST(TrainingLog, ComparesTheLastSevenDaysWithTheLastTwentyEight)
{
    const std::vector<LogEntry> entries{
        {.day = day(2026, 10, 12), .load = 400.0}, {.day = day(2026, 10, 19), .load = 60.0},
        {.day = day(2026, 11, 1), .load = 80.0},   {.day = day(2026, 11, 9), .load = 5.0},
        {.day = day(2026, 11, 10), .load = 30.0},  {.day = day(2026, 11, 16), .load = 90.0},
    };
    const auto found = training_log(entries).balance;
    ASSERT_TRUE(found.has_value());
    const LoadBalance balance = found.value_or(LoadBalance{});
    EXPECT_EQ(balance.as_of, day(2026, 11, 16));
    EXPECT_DOUBLE_EQ(balance.acute_load, 90.0 + 30.0);
    EXPECT_DOUBLE_EQ(balance.chronic_load, 90.0 + 30.0 + 5.0 + 80.0);
    EXPECT_DOUBLE_EQ(balance.ratio.value_or(0.0), 120.0 / (205.0 / 4.0));
}

TEST(TrainingLog, HasNoBalanceWithoutAnyLoad)
{
    const std::vector<LogEntry> entries{
        {.day = day(2026, 11, 2), .distance_m = 5000.0, .active_s = 1500.0}};
    const auto log = training_log(entries);
    EXPECT_EQ(log.weeks.size(), 1U);
    EXPECT_FALSE(log.balance.has_value());
    EXPECT_TRUE(training_log({}).weeks.empty());
}
