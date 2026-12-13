#include <filesystem>

#include <gtest/gtest.h>

#include "jolteon/fit/decoder.h"
#include "jolteon/library/read_file.h"

#include "support/fixtures.h"

namespace
{
    std::filesystem::path fixture_directory()
    {
        return std::filesystem::path{JOLTEON_FIXTURES_DIR};
    }
}

TEST(Fixtures, AreTheBytesTheirGeneratorWrites)
{
    for(const auto & fixture : jolteon::test::fixtures())
    {
        const auto committed = jolteon::library::read_file(fixture_directory() / fixture.name);
        ASSERT_TRUE(committed.has_value()) << fixture.name << ": run make fixtures";
        EXPECT_EQ(*committed, fixture.bytes) << fixture.name << ": run make fixtures";
    }
}

TEST(Fixtures, AllDecode)
{
    for(const auto & fixture : jolteon::test::fixtures())
    {
        const auto files = jolteon::fit::decode(fixture.bytes);
        EXPECT_TRUE(files.has_value()) << fixture.name;
    }
}
