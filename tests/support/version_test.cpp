#include <format>
#include <regex>
#include <string>

#include <gtest/gtest.h>

#include "jolteon/support/version.h"

TEST(Version, IsThreeNumbersSeparatedByDots)
{
    const std::regex semver{R"(\d+\.\d+\.\d+)"};
    EXPECT_TRUE(std::regex_match(std::string{jolteon::support::version()}, semver));
}

TEST(Version, LineNamesTheProgramAndItsVersion)
{
    EXPECT_EQ(jolteon::support::version_line(),
              std::format("jolteon {}", jolteon::support::version()));
}
