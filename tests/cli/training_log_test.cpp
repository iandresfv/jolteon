#include <chrono>
#include <filesystem>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/training_log.h"
#include "jolteon/metrics/training_log.h"

#include "cli/scratch_file.h"

using jolteon::cli::print_training_log;
using jolteon::metrics::LoadBalance;
using jolteon::metrics::TrainingLog;
using jolteon::metrics::WeekSummary;

namespace
{
    std::chrono::sys_days day(int year, unsigned month, unsigned day_of_month)
    {
        return std::chrono::sys_days{std::chrono::year{year} / std::chrono::month{month} /
                                     std::chrono::day{day_of_month}};
    }

    TrainingLog three_weeks()
    {
        return TrainingLog{.weeks = {WeekSummary{.monday = day(2026, 10, 26),
                                                 .week = {.year = 2026, .number = 44}},
                                     WeekSummary{.monday = day(2026, 11, 2),
                                                 .week = {.year = 2026, .number = 45},
                                                 .activities = 2,
                                                 .distance_m = 15000.0,
                                                 .active_s = 4500.0,
                                                 .load = 150.0},
                                     WeekSummary{.monday = day(2026, 11, 9),
                                                 .week = {.year = 2026, .number = 46},
                                                 .activities = 1,
                                                 .distance_m = 8000.0,
                                                 .active_s = 2400.0}},
                           .balance = LoadBalance{.as_of = day(2026, 11, 10),
                                                  .acute_load = 0.0,
                                                  .chronic_load = 150.0,
                                                  .ratio = 0.0}};
    }
}

TEST(TrainingLogCommand, PrintsTheLastWeeksAndTheLoadBalance)
{
    std::ostringstream out{};
    print_training_log(three_weeks(), 2, out);
    EXPECT_EQ(out.str(), "week      starts      activities  distance     time  load\n"
                         "2026-W45  2026-11-02           2  15.00 km  1:15:00   150\n"
                         "2026-W46  2026-11-09           1   8.00 km    40:00     -\n"
                         "\n"
                         "as of 2026-11-10\n"
                         "7-day load      0\n"
                         "28-day load   150\n"
                         "ratio        0.00\n");
}

TEST(TrainingLogCommand, ReadsAFolderAndReportsTheFilesItSkips)
{
    const auto folder = std::filesystem::path{::testing::TempDir()} / "jolteon_log_folder";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    std::filesystem::copy_file(std::filesystem::path{JOLTEON_EXAMPLES_DIR} / "morning-run.fit",
                               folder / "morning-run.fit");
    const auto broken =
        jolteon::test::write_text("jolteon_log_folder/broken.fit", "not a fit file at all");
    const auto athlete =
        jolteon::test::write_text("jolteon_log_athlete.conf", "max_hr = 190\nrest_hr = 50\n");

    std::ostringstream out{};
    std::ostringstream err{};
    const int status = jolteon::cli::training_log(
        folder, {.weeks = 1, .athlete = {.file = athlete.string()}}, out, err);
    EXPECT_EQ(status, jolteon::cli::exit_success);
    EXPECT_EQ(err.str().rfind("skipped " + broken.string() + ": ", 0), 0U);
    EXPECT_EQ(out.str().rfind("week      starts      activities  distance   time  load\n"
                              "2026-W45  2026-11-02           1   5.00 km  24:07    44\n",
                              0),
              0U);
}

TEST(TrainingLogCommand, RefusesZeroWeeksAndAMissingFolder)
{
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(jolteon::cli::training_log("unused", {.weeks = 0}, out, err),
              jolteon::cli::exit_usage);
    const auto athlete = jolteon::test::write_text("jolteon_log_empty.conf", "");
    const auto missing = std::filesystem::path{::testing::TempDir()} / "jolteon_log_missing";
    EXPECT_EQ(
        jolteon::cli::training_log(missing, {.athlete = {.file = athlete.string()}}, out, err),
        jolteon::cli::exit_failure);
}
