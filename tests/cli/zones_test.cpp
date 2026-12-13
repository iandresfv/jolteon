#include <array>
#include <cstdint>
#include <sstream>

#include <gtest/gtest.h>

#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/zones.h"

#include "cli/scratch_file.h"
#include "metrics/samples.h"

using jolteon::cli::print_zones;
using jolteon::test::activity_of;

TEST(ZonesCommand, PrintsTheTimeAndShareOfEachZone)
{
    constexpr std::array<std::uint8_t, 3> bounds{130, 150, 170};
    const auto activity = activity_of({{.at_s = 0, .heart_rate_bpm = 120},
                                       {.at_s = 60, .heart_rate_bpm = 125},
                                       {.at_s = 240, .heart_rate_bpm = 160},
                                       {.at_s = 300, .heart_rate_bpm = 180}});
    std::ostringstream out{};
    print_zones(activity, bounds, out);
    EXPECT_EQ(out.str(), "zone    up to  time  share\n"
                         "   1  130 bpm  1:00   20 %\n"
                         "   2  150 bpm  0:00    0 %\n"
                         "   3  170 bpm  4:00   80 %\n");
}

TEST(ZonesCommand, AsksForAMaximumHeartRate)
{
    const auto path = jolteon::test::write_text("jolteon_zones_empty.conf", "rest_hr = 50\n");
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(jolteon::cli::zones("unused.fit", {.file = path.string()}, out, err),
              jolteon::cli::exit_usage);
    EXPECT_EQ(err.str(),
              "zones need a maximum heart rate: pass --max-hr, or set max_hr or zones in " +
                  path.string() + "\n");
}
