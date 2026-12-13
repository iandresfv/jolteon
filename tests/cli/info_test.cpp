#include <filesystem>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/info.h"

#include "cli/sample_activity.h"

using jolteon::cli::InfoOptions;
using jolteon::cli::print_info;
using jolteon::test::sample_activity;

namespace
{
    std::string printed(const jolteon::activity::Activity & activity, const InfoOptions & options)
    {
        std::ostringstream out{};
        print_info(activity, options, out);
        return out.str();
    }
}

TEST(InfoCommand, PrintsTheOverviewTheWatchTotalsAndTheMessageCounts)
{
    EXPECT_EQ(printed(sample_activity(), {}), "device        development, Synthetic Watch,"
                                              " product 1, software 12.34, serial hidden\n"
                                              "sport         running / trail\n"
                                              "start         2024-11-08T11:33:20Z\n"
                                              "samples       2 (heart rate 2, position 2, distance"
                                              " 2, speed 2, altitude 2, cadence 0, power 0)\n"
                                              "laps          2\n"
                                              "sessions      1\n"
                                              "pauses        1 (0:30 in total)\n"
                                              "beat-to-beat  3 intervals\n"
                                              "\n"
                                              "watch totals\n"
                                              "  elapsed         15:30\n"
                                              "  timer           14:51\n"
                                              "  distance        3.00 km\n"
                                              "  avg pace        4:57 /km\n"
                                              "  avg heart rate  152 bpm\n"
                                              "  max heart rate  171 bpm\n"
                                              "  ascent          12 m\n"
                                              "  descent         10 m\n"
                                              "  calories        250 kcal\n"
                                              "\n"
                                              "messages\n"
                                              "  file_id (0)   1\n"
                                              "  session (18)  1\n"
                                              "  lap (19)      2\n"
                                              "  record (20)   2\n"
                                              "  65280         3\n");
}

TEST(InfoCommand, PrintsTheSerialNumberOnlyWhenAsked)
{
    EXPECT_NE(
        printed(sample_activity(), {.show_serial = true}).find("software 12.34, serial 12345\n"),
        std::string::npos);
}

TEST(InfoCommand, PrintsAnActivityWithoutSessionsSportOrStart)
{
    const jolteon::activity::Activity bare{};
    const std::string text = printed(bare, {});
    EXPECT_NE(text.find("device        -\nsport         -\nstart         -\n"), std::string::npos);
    EXPECT_NE(text.find("watch totals\n  -\n"), std::string::npos);
}

TEST(InfoCommand, ReadsAFixtureFile)
{
    std::ostringstream out{};
    std::ostringstream err{};
    const auto path = std::filesystem::path{JOLTEON_FIXTURES_DIR} / "minimal.fit";
    EXPECT_EQ(jolteon::cli::info(path, {}, out, err), jolteon::cli::exit_success);
    EXPECT_NE(out.str().find("start         2024-11-08T11:33:20Z\n"), std::string::npos);
    EXPECT_EQ(err.str(), "");
}
