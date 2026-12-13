#include <filesystem>
#include <sstream>

#include <gtest/gtest.h>

#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/splits.h"

#include "metrics/samples.h"

using jolteon::cli::print_splits;
using jolteon::test::activity_of;

TEST(SplitsCommand, PrintsOneRowPerSplit)
{
    const auto activity = activity_of(
        {{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 100, .altitude_m = 10.0},
         {.at_s = 200, .distance_m = 600.0, .heart_rate_bpm = 120, .altitude_m = 16.0},
         {.at_s = 400, .distance_m = 1200.0, .heart_rate_bpm = 150, .altitude_m = 22.0},
         {.at_s = 500, .distance_m = 1500.0, .heart_rate_bpm = 160, .altitude_m = 19.0}});
    std::ostringstream out{};
    print_splits(activity, 1000.0, out);
    EXPECT_EQ(out.str(), "split  distance  time      pace  avg hr  climb\n"
                         "    1   1.00 km  5:33  5:33 /km     132  +10 m\n"
                         "    2   0.50 km  2:47  5:33 /km     156   -1 m\n");
}

TEST(SplitsCommand, FailsOnAMissingFile)
{
    std::ostringstream out{};
    std::ostringstream err{};
    const auto path = std::filesystem::path{::testing::TempDir()} / "jolteon_splits_missing.fit";
    EXPECT_EQ(jolteon::cli::splits(path, 1000.0, out, err), jolteon::cli::exit_failure);
    EXPECT_FALSE(err.str().empty());
}

TEST(SplitsCommand, RefusesALengthThatIsNotPositive)
{
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(jolteon::cli::splits("unused.fit", 0.0, out, err), jolteon::cli::exit_usage);
    EXPECT_EQ(err.str(), "--every: the split length must be a positive number of metres, not 0\n");
}

TEST(SplitsCommand, PrintsAClimbThatRoundsToZeroWithoutASign)
{
    const auto activity = activity_of({{.at_s = 0, .distance_m = 0.0, .altitude_m = 10.0},
                                       {.at_s = 100, .distance_m = 500.0, .altitude_m = 9.7}});
    std::ostringstream out{};
    print_splits(activity, 1000.0, out);
    EXPECT_EQ(out.str(), "split  distance  time      pace  avg hr  climb\n"
                         "    1   0.50 km  1:40  3:20 /km       -   +0 m\n");
}
