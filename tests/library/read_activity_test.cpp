#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/library/read_activity.h"

#include "support/fit_builder.h"

using jolteon::library::read_activity;
using jolteon::test::FitBuilder;
using jolteon::test::little;

namespace
{
    std::filesystem::path write_scratch(const std::string & name,
                                        const std::vector<std::byte> & bytes)
    {
        const auto path = std::filesystem::path{::testing::TempDir()} / name;
        std::ofstream output{path, std::ios::binary};
        for(const std::byte next : bytes)
        {
            output.put(static_cast<char>(next));
        }
        return path;
    }
}

TEST(ReadActivity, BuildsTheActivityOfAFile)
{
    const auto loaded = read_activity(std::filesystem::path{JOLTEON_FIXTURES_DIR} / "minimal.fit");
    ASSERT_TRUE(loaded.has_value()) << loaded.error();
    EXPECT_EQ(loaded->samples.size(), 3U);
}

TEST(ReadActivity, ReportsAFileThatDoesNotDecode)
{
    const auto path = write_scratch("jolteon_read_activity_not_fit.fit",
                                    std::vector<std::byte>(20, std::byte{0}));
    const auto loaded = read_activity(path);
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error().rfind(path.string() + ": not_fit at byte 8", 0), 0U);
}

TEST(ReadActivity, ReportsAFileThatIsNotAnActivity)
{
    const auto bytes =
        FitBuilder{}
            .definition({.local_type = 0, .global_number = 0, .fields = {{0, 1, 0x00}}})
            .data(0, little(6, 1))
            .build();
    const auto path = write_scratch("jolteon_read_activity_course.fit", bytes);
    const auto loaded = read_activity(path);
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), path.string() + ": not an activity: the file's type is 6");
}

TEST(ReadActivity, ReportsAMissingFile)
{
    const auto loaded = read_activity(std::filesystem::path{::testing::TempDir()} /
                                      "jolteon_read_activity_missing.fit");
    EXPECT_FALSE(loaded.has_value());
}
