#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/metrics/athlete.h"
#include "jolteon/support/config.h"

using jolteon::metrics::Athlete;
using jolteon::metrics::athlete_from;
using jolteon::metrics::Sex;
using jolteon::metrics::zone_bounds;
using jolteon::support::Config;

namespace
{
    auto athlete_of(std::string_view text)
    {
        const auto config = Config::parse(text);
        EXPECT_TRUE(config.has_value());
        return athlete_from(config.value_or(Config{}));
    }

    std::string error_of(std::string_view text)
    {
        const auto athlete = athlete_of(text);
        return athlete.has_value() ? std::string{} : jolteon::support::describe(athlete.error());
    }
}

TEST(AthleteFrom, ReadsEveryKey)
{
    const auto athlete =
        athlete_of("max_hr = 190\nrest_hr = 48\nsex = female\nzones = 120, 140,155 ,170, 190\n");
    ASSERT_TRUE(athlete.has_value());
    EXPECT_EQ(*athlete, (Athlete{.max_heart_rate_bpm = 190,
                                 .resting_heart_rate_bpm = 48,
                                 .sex = Sex::female,
                                 .zone_upper_bpm = {120, 140, 155, 170, 190}}));
}

TEST(AthleteFrom, LeavesMissingValuesEmpty)
{
    const auto athlete = athlete_of("");
    ASSERT_TRUE(athlete.has_value());
    EXPECT_EQ(*athlete, Athlete{});
}

TEST(AthleteFrom, ReportsWrongValuesWithTheirLine)
{
    EXPECT_EQ(error_of("max_hr = 300\n"),
              "line 1: max_hr: 300 is not a heart rate in beats per minute");
    EXPECT_EQ(error_of("max_hr = 0\n"),
              "line 1: max_hr: 0 is not a heart rate in beats per minute");
    EXPECT_EQ(error_of("\nsex = other\n"), "line 2: sex: expected male or female, not other");
    EXPECT_EQ(error_of("zones = 120, 110\n"),
              "line 1: zones: expected rising heart rates separated by commas, like 120, 140");
    EXPECT_EQ(error_of("zones = 120, x\n"),
              "line 1: zones: expected rising heart rates separated by commas, like 120, 140");
    EXPECT_EQ(error_of("max_heart_rate = 190\n"), "line 1: unknown key max_heart_rate");
}

TEST(ZoneBounds, PrefersTheAthletesOwnZones)
{
    EXPECT_EQ(zone_bounds(Athlete{.max_heart_rate_bpm = 190, .zone_upper_bpm = {130, 150}}),
              (std::vector<std::uint8_t>{130, 150}));
}

TEST(ZoneBounds, DerivesFivePercentagesOfTheMaximum)
{
    EXPECT_EQ(zone_bounds(Athlete{.max_heart_rate_bpm = 190}),
              (std::vector<std::uint8_t>{114, 133, 152, 171, 190}));
    EXPECT_TRUE(zone_bounds(Athlete{}).empty());
}
