#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/activity/builder.h"
#include "jolteon/fit/decoder.h"

#include "support/example.h"

namespace
{
    std::vector<std::byte> committed_example()
    {
        std::ifstream input{std::filesystem::path{JOLTEON_EXAMPLES_DIR} / "morning-run.fit",
                            std::ios::binary};
        std::vector<std::byte> bytes{};
        for(auto next = std::istreambuf_iterator<char>{input};
            next != std::istreambuf_iterator<char>{}; ++next)
        {
            bytes.push_back(static_cast<std::byte>(*next));
        }
        return bytes;
    }
}

TEST(Example, IsTheOutputOfItsGenerator)
{
    EXPECT_EQ(committed_example(), jolteon::test::morning_run());
}

TEST(Example, IsAFiveKilometreRunWithFiveLapsAndOnePause)
{
    const auto files = jolteon::fit::decode(jolteon::test::morning_run());
    ASSERT_TRUE(files.has_value());
    const auto activity = jolteon::activity::build(files->front());
    ASSERT_TRUE(activity.has_value());
    EXPECT_EQ(activity->laps.size(), 5U);
    EXPECT_EQ(activity->pauses.size(), 1U);
    EXPECT_GE(activity->samples.back().distance_m.value_or(0.0), 5000.0);
    EXPECT_EQ(activity->sessions.size(), 1U);
}
