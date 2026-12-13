#include <filesystem>
#include <string>

#include <gtest/gtest.h>

#include "jolteon/cli/athlete.h"
#include "jolteon/metrics/athlete.h"

#include "cli/scratch_file.h"

using jolteon::cli::AthleteOptions;
using jolteon::cli::resolve_athlete;
using jolteon::metrics::Athlete;
using jolteon::metrics::Sex;
using jolteon::test::write_text;

TEST(ResolveAthlete, ReadsTheGivenFile)
{
    const auto path =
        write_text("jolteon_athlete.conf", "max_hr = 190\nrest_hr = 50\nsex = female\n");
    const auto athlete = resolve_athlete(AthleteOptions{.file = path.string()});
    ASSERT_TRUE(athlete.has_value()) << athlete.error();
    EXPECT_EQ(
        *athlete,
        (Athlete{.max_heart_rate_bpm = 190, .resting_heart_rate_bpm = 50, .sex = Sex::female}));
}

TEST(ResolveAthlete, LetsFlagsWinOverTheFile)
{
    const auto path =
        write_text("jolteon_athlete_flags.conf", "max_hr = 190\nrest_hr = 50\nsex = female\n");
    const auto athlete = resolve_athlete(
        AthleteOptions{.max_heart_rate_bpm = 185, .sex = "male", .file = path.string()});
    ASSERT_TRUE(athlete.has_value()) << athlete.error();
    EXPECT_EQ(*athlete,
              (Athlete{.max_heart_rate_bpm = 185, .resting_heart_rate_bpm = 50, .sex = Sex::male}));
}

TEST(ResolveAthlete, ReportsAMistakeInTheFileWithItsPathAndLine)
{
    const auto path = write_text("jolteon_athlete_bad.conf", "max_hr = 190\nmax_hr = 185\n");
    const auto athlete = resolve_athlete(AthleteOptions{.file = path.string()});
    ASSERT_FALSE(athlete.has_value());
    EXPECT_EQ(athlete.error(), path.string() + ": line 2: max_hr is set twice");
}

TEST(ResolveAthlete, ReportsAGivenFileThatIsMissing)
{
    const auto path = std::filesystem::path{::testing::TempDir()} / "jolteon_athlete_missing.conf";
    EXPECT_FALSE(resolve_athlete(AthleteOptions{.file = path.string()}).has_value());
}

TEST(ResolveAthlete, RefusesAFlagOutsideTheHeartRateRange)
{
    const auto path = write_text("jolteon_athlete_empty.conf", "");
    const auto athlete =
        resolve_athlete(AthleteOptions{.resting_heart_rate_bpm = 0, .file = path.string()});
    ASSERT_FALSE(athlete.has_value());
    EXPECT_EQ(athlete.error(), "--rest-hr: 0 is not a heart rate in beats per minute");
}
