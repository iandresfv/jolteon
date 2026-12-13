#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

#include <gtest/gtest.h>

#include "jolteon/support/config.h"

using jolteon::support::Config;
using jolteon::support::ConfigError;
using jolteon::support::describe;
using jolteon::support::parse_integer;

TEST(Config, ReadsKeysAndValuesIgnoringCommentsAndBlankLines)
{
    const auto config = Config::parse("# athlete\n\n  max_hr = 190  \nsex=female # since 2020\n");
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->entry("max_hr").transform([](const auto & entry) { return entry.value; }),
              "190");
    EXPECT_EQ(config->entry("max_hr").transform([](const auto & entry) { return entry.line; }), 3U);
    EXPECT_EQ(config->entry("sex").transform([](const auto & entry) { return entry.value; }),
              "female");
    EXPECT_FALSE(config->entry("rest_hr").has_value());
}

TEST(Config, RefusesALineWithoutAnEqualsSign)
{
    const auto config = Config::parse("max_hr = 190\nresting 50\n");
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), (ConfigError{.line = 2, .message = "expected key = value"}));
    EXPECT_EQ(describe(config.error()), "line 2: expected key = value");
}

TEST(Config, RefusesAKeySetTwice)
{
    const auto config = Config::parse("max_hr = 190\nmax_hr = 185\n");
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(describe(config.error()), "line 2: max_hr is set twice");
}

TEST(Config, ReadsWholeNumbers)
{
    const auto config = Config::parse("max_hr = 190\nrest_hr = fifty\n");
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->integer("max_hr").value_or(std::nullopt), std::optional<std::int64_t>{190});
    EXPECT_TRUE(config->integer("missing").has_value());
    EXPECT_EQ(config->integer("missing").value_or(std::optional<std::int64_t>{7}), std::nullopt);
    ASSERT_FALSE(config->integer("rest_hr").has_value());
    EXPECT_EQ(describe(config->integer("rest_hr").error()),
              "line 2: rest_hr: fifty is not a whole number");
}

TEST(Config, ReportsTheFirstUnknownKey)
{
    const auto config = Config::parse("max_hr = 190\nmaxhr = 185\n");
    ASSERT_TRUE(config.has_value());
    constexpr std::array<std::string_view, 1> known{"max_hr"};
    EXPECT_EQ(config->unknown_key(known), (ConfigError{.line = 2, .message = "unknown key maxhr"}));
}

TEST(ParseInteger, RefusesTextAroundTheNumber)
{
    EXPECT_EQ(parse_integer("42"), 42);
    EXPECT_EQ(parse_integer("-7"), -7);
    EXPECT_FALSE(parse_integer("42 bpm").has_value());
    EXPECT_FALSE(parse_integer("").has_value());
}
