#include <filesystem>
#include <sstream>

#include <gtest/gtest.h>

#include "jolteon/cli/best.h"
#include "jolteon/cli/exit_code.h"

#include "metrics/samples.h"

using jolteon::cli::print_best;
using jolteon::test::activity_of;

TEST(BestCommand, PrintsEffortsAndPeaksWithAGapForWhatTheActivityCannotReach)
{
    const auto activity = activity_of({{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 120},
                                       {.at_s = 100, .distance_m = 400.0, .heart_rate_bpm = 140},
                                       {.at_s = 200, .distance_m = 900.0, .heart_rate_bpm = 160},
                                       {.at_s = 300, .distance_m = 1200.0, .heart_rate_bpm = 150}});
    std::ostringstream out{};
    print_best(activity, out);
    EXPECT_EQ(out.str(), "best effort    time      pace\n"
                         "400 m          1:20  3:20 /km\n"
                         "1 km           3:53  3:53 /km\n"
                         "1 mile            -         -\n"
                         "5 km              -         -\n"
                         "10 km             -         -\n"
                         "half marathon     -         -\n"
                         "marathon          -         -\n"
                         "\n"
                         "peak average  heart rate  power\n"
                         "1 min            160 bpm      -\n"
                         "5 min            150 bpm      -\n"
                         "20 min                 -      -\n");
}

TEST(BestCommand, FailsOnAMissingFile)
{
    std::ostringstream out{};
    std::ostringstream err{};
    const auto path = std::filesystem::path{::testing::TempDir()} / "jolteon_best_missing.fit";
    EXPECT_EQ(jolteon::cli::best(path, out, err), jolteon::cli::exit_failure);
    EXPECT_FALSE(err.str().empty());
}
