#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/summary.h"
#include "jolteon/metrics/athlete.h"

#include "cli/sample_activity.h"
#include "cli/scratch_file.h"
#include "metrics/samples.h"

using jolteon::cli::print_summary;
using jolteon::metrics::Athlete;
using jolteon::test::activity_of;

namespace
{
    jolteon::activity::Activity steady_run()
    {
        auto built = activity_of(
            {{.at_s = 0, .distance_m = 0.0, .heart_rate_bpm = 120, .altitude_m = 10.0},
             {.at_s = 300, .distance_m = 1000.0, .heart_rate_bpm = 140, .altitude_m = 14.0},
             {.at_s = 600, .distance_m = 2000.0, .heart_rate_bpm = 150, .altitude_m = 11.0}});
        built.sessions = jolteon::test::sample_activity().sessions;
        return built;
    }
}

TEST(SummaryCommand, PrintsComputedValuesNextToTheWatchs)
{
    std::ostringstream out{};
    print_summary(steady_run(), Athlete{.max_heart_rate_bpm = 200, .resting_heart_rate_bpm = 50},
                  out);
    EXPECT_EQ(out.str(), "                computed     watch\n"
                         "distance         2.00 km   3.00 km\n"
                         "time               10:00     14:51\n"
                         "elapsed            10:00     15:30\n"
                         "pace            5:00 /km  4:57 /km\n"
                         "avg heart rate   145 bpm   152 bpm\n"
                         "max heart rate   150 bpm   171 bpm\n"
                         "ascent               4 m      12 m\n"
                         "\n"
                         "decoupling  6.7 %\n"
                         "load        14\n");
}

TEST(SummaryCommand, LeavesTheLoadOutWithoutTheAthletesHeartRates)
{
    std::ostringstream out{};
    print_summary(steady_run(), Athlete{}, out);
    EXPECT_NE(out.str().find("load        -\n"), std::string::npos);
}

TEST(SummaryCommand, RefusesAnAthleteFileWithAMistake)
{
    const auto path = jolteon::test::write_text("jolteon_summary_bad.conf", "max_hr: 190\n");
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(jolteon::cli::summary("unused.fit", {.file = path.string()}, out, err),
              jolteon::cli::exit_usage);
    EXPECT_EQ(err.str(), path.string() + ": line 1: expected key = value\n");
}
