#include <filesystem>
#include <sstream>

#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/laps.h"

#include "cli/sample_activity.h"

using jolteon::cli::print_laps;
using jolteon::test::sample_activity;

TEST(LapsCommand, PrintsOneRowPerLap)
{
    std::ostringstream out{};
    print_laps(sample_activity(), out);
    EXPECT_EQ(out.str(), "lap  start   time  elapsed  distance      pace  avg"
                         " hr  max hr  cadence  ascent  intensity  trigger\n"
                         "  1   0:00  10:00    10:30   2.00 km  5:00 /km     150"
                         "     165       85      12  active     distance\n"
                         "  2  10:30   4:51     5:00   1.00 km  4:50 /km      "
                         " -       -        -       -  cooldown   session_end\n");
}

TEST(LapsCommand, PrintsOnlyTheHeadingsWithoutLaps)
{
    std::ostringstream out{};
    print_laps(jolteon::activity::Activity{}, out);
    EXPECT_EQ(out.str(), "lap  start  time  elapsed  distance  pace  avg hr"
                         "  max hr  cadence  ascent  intensity  trigger\n");
}

TEST(LapsCommand, FailsOnAMissingFile)
{
    std::ostringstream out{};
    std::ostringstream err{};
    const auto path = std::filesystem::path{::testing::TempDir()} / "jolteon_laps_missing.fit";
    EXPECT_EQ(jolteon::cli::laps(path, out, err), jolteon::cli::exit_failure);
    EXPECT_EQ(out.str(), "");
    EXPECT_FALSE(err.str().empty());
}
