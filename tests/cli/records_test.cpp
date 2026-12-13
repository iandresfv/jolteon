#include <filesystem>
#include <sstream>

#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/records.h"

#include "cli/sample_activity.h"

using jolteon::cli::print_records;
using jolteon::cli::RecordFormat;
using jolteon::test::sample_activity;

TEST(RecordsCommand, PrintsOneRowPerSample)
{
    std::ostringstream out{};
    print_records(sample_activity(), RecordFormat::table, out);
    EXPECT_EQ(out.str(), "time  distance m  speed m/s      pace   hr  cadence"
                         "  altitude m  power  latitude   longitude\n"
                         "0:00         0.0       3.00  5:33 /km  120     "
                         "   -        20.0      -  1.000000  -30.000000\n"
                         "0:10        30.0       3.00  5:33 /km  130     "
                         "   -        21.5      -  1.000100  -29.999900\n");
}

TEST(RecordsCommand, PrintsCsvWithEmptyCellsForMissingSensors)
{
    std::ostringstream out{};
    print_records(sample_activity(), RecordFormat::csv, out);
    EXPECT_EQ(out.str(), "time,elapsed_s,latitude_deg,longitude_deg,al"
                         "titude_m,distance_m,speed_mps,heart_rate_bpm,"
                         "cadence_rpm,power_w,temperature_c\n"
                         "2024-11-08T11:33:20Z,0,1,-30,20,0,3,120,,,\n"
                         "2024-11-08T11:33:30Z,10,1.0001,-29.9999,21.5,30,3,130,,,\n");
}

TEST(RecordsCommand, PrintsOnlyTheHeadingsWithoutSamples)
{
    std::ostringstream out{};
    print_records(jolteon::activity::Activity{}, RecordFormat::csv, out);
    EXPECT_EQ(out.str(), "time,elapsed_s,latitude_deg,longitude_deg,al"
                         "titude_m,distance_m,speed_mps,heart_rate_bpm,"
                         "cadence_rpm,power_w,temperature_c\n");
}

TEST(RecordsCommand, ReadsAFixtureFile)
{
    std::ostringstream out{};
    std::ostringstream err{};
    const auto path = std::filesystem::path{JOLTEON_FIXTURES_DIR} / "minimal.fit";
    EXPECT_EQ(jolteon::cli::records(path, RecordFormat::csv, out, err), jolteon::cli::exit_success);
    EXPECT_EQ(err.str(), "");
}
