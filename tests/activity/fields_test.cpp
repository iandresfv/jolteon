#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/activity/fields.h"
#include "jolteon/fit/value.h"
#include "jolteon/support/fit_time.h"

#include "activity/message_builder.h"

using jolteon::activity::degrees_field;
using jolteon::activity::integer_field;
using jolteon::activity::narrow_field;
using jolteon::activity::physical_elements;
using jolteon::activity::physical_field;
using jolteon::activity::text_field;
using jolteon::activity::time_field;
using jolteon::fit::Absent;
using jolteon::fit::Array;
using jolteon::fit::Bytes;
using jolteon::test::message;

namespace
{
    constexpr std::uint16_t record{20};
    constexpr std::uint16_t unknown_message{0xFF01};
}

TEST(IntegerField, ReadsSignedAndUnsignedValues)
{
    const auto read = message(record, {{3, std::uint64_t{142}}, {13, std::int64_t{-5}}});
    EXPECT_EQ(integer_field(read, 3), 142);
    EXPECT_EQ(integer_field(read, 13), -5);
}

TEST(IntegerField, HasNoValueForAbsentMissingOrOtherKinds)
{
    const auto read = message(record, {{3, Absent{}},
                                       {4, 1.5},
                                       {5, std::string{"x"}},
                                       {6, Bytes{std::byte{1}}},
                                       {7, Array{std::uint64_t{1}}},
                                       {8, std::numeric_limits<std::uint64_t>::max()}});
    for(const std::uint8_t number : std::vector<std::uint8_t>{2, 3, 4, 5, 6, 7, 8})
    {
        EXPECT_FALSE(integer_field(read, number).has_value()) << int{number};
    }
}

TEST(NarrowField, RefusesAValueOutsideTheTargetType)
{
    const auto read = message(record, {{3, std::uint64_t{300}}, {13, std::int64_t{-1}}});
    EXPECT_FALSE(narrow_field<std::uint8_t>(read, 3).has_value());
    EXPECT_EQ(narrow_field<std::uint16_t>(read, 3), 300);
    EXPECT_FALSE(narrow_field<std::uint8_t>(read, 13).has_value());
    EXPECT_EQ(narrow_field<std::int8_t>(read, 13), -1);
}

TEST(PhysicalField, AppliesTheProfileScaleAndOffset)
{
    const auto read = message(
        record, {{5, std::uint64_t{12345}}, {78, std::uint64_t{2600}}, {3, std::uint64_t{142}}});
    EXPECT_DOUBLE_EQ(physical_field(read, 5).value_or(0.0), 123.45);
    EXPECT_DOUBLE_EQ(physical_field(read, 78).value_or(0.0), 20.0);
    EXPECT_DOUBLE_EQ(physical_field(read, 3).value_or(0.0), 142.0);
}

TEST(PhysicalField, KeepsTheRawValueOfAFieldTheProfileDoesNotKnow)
{
    const auto read = message(unknown_message, {{5, std::uint64_t{12345}}, {6, 2.5}});
    EXPECT_DOUBLE_EQ(physical_field(read, 5).value_or(0.0), 12345.0);
    EXPECT_DOUBLE_EQ(physical_field(read, 6).value_or(0.0), 2.5);
}

TEST(PhysicalField, HasNoValueForAnAbsentField)
{
    const auto read = message(record, {{5, Absent{}}});
    EXPECT_FALSE(physical_field(read, 5).has_value());
}

TEST(PhysicalElements, ScalesEveryPresentElementOfAnArray)
{
    const auto hrv = message(78, {{0, Array{std::uint64_t{800}, Absent{}, std::uint64_t{1250}}}});
    EXPECT_EQ(physical_elements(hrv, 0), (std::vector{0.8, 1.25}));
}

TEST(PhysicalElements, TreatsASingleValueAsOneElement)
{
    const auto hrv = message(78, {{0, std::uint64_t{800}}});
    EXPECT_EQ(physical_elements(hrv, 0), (std::vector{0.8}));
    EXPECT_TRUE(physical_elements(hrv, 1).empty());
}

TEST(TextField, ReadsOnlyStrings)
{
    const auto read = message(0, {{8, std::string{"Synthetic Watch"}}, {2, std::uint64_t{1}}});
    EXPECT_EQ(text_field(read, 8), "Synthetic Watch");
    EXPECT_FALSE(text_field(read, 2).has_value());
}

TEST(TimeField, ConvertsFitSeconds)
{
    const auto read = message(record, {{253, std::uint64_t{1100000000}}});
    EXPECT_EQ(time_field(read, 253), jolteon::support::from_fit_time(1100000000));
}

TEST(DegreesField, ConvertsSemicircles)
{
    const auto read =
        message(record, {{0, std::int64_t{1073741824}}, {1, std::int64_t{-1073741824}}});
    EXPECT_DOUBLE_EQ(degrees_field(read, 0).value_or(0.0), 90.0);
    EXPECT_DOUBLE_EQ(degrees_field(read, 1).value_or(0.0), -90.0);
}
