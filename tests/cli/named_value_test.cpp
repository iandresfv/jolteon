#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "jolteon/cli/named_value.h"
#include "jolteon/fit/value.h"
#include "jolteon/profile/profile.h"

using jolteon::cli::is_serial_number;
using jolteon::cli::named_value;
using jolteon::fit::Absent;
using jolteon::fit::Array;
using jolteon::fit::Value;
using jolteon::profile::find_field;

namespace
{
    std::string named(std::uint16_t message, std::uint8_t field, const Value & value)
    {
        const auto info = find_field(message, field);
        if(!info.has_value())
        {
            ADD_FAILURE() << "no field " << message << ":" << int{field};
            return {};
        }
        return named_value(value, *info);
    }
}

TEST(NamedValue, ScalesNumbersAndAddsUnits)
{
    EXPECT_EQ(named(20, 5, Value{std::uint64_t{12345}}), "123.45 m");
    EXPECT_EQ(named(20, 78, Value{std::uint64_t{2600}}), "20 m");
    EXPECT_EQ(named(20, 3, Value{std::uint64_t{142}}), "142 bpm");
    EXPECT_EQ(named(20, 13, Value{std::int64_t{-3}}), "-3 C");
    EXPECT_EQ(named(23, 5, Value{std::uint64_t{1234}}), "12.34");
}

TEST(NamedValue, PrintsTimesInUtcAndLocalTime)
{
    EXPECT_EQ(named(20, 253, Value{std::uint64_t{1100000000}}), "2024-11-08T11:33:20Z");
    EXPECT_EQ(named(34, 5, Value{std::uint64_t{1100000000}}), "2024-11-08T11:33:20 local");
}

TEST(NamedValue, PrintsPositionsInDegrees)
{
    EXPECT_EQ(named(20, 0, Value{std::int64_t{1073741824}}), "90.0000000 deg");
    EXPECT_EQ(named(20, 1, Value{std::int64_t{-357913941}}), "-30.0000000 deg");
}

TEST(NamedValue, NamesKnownEnumValuesAndKeepsOthersAsNumbers)
{
    EXPECT_EQ(named(18, 5, Value{std::uint64_t{1}}), "running");
    EXPECT_EQ(named(18, 5, Value{std::uint64_t{200}}), "200");
}

TEST(NamedValue, KeepsAbsentValuesAndStringsAsTheyAre)
{
    EXPECT_EQ(named(20, 3, Value{Absent{}}), "-");
    EXPECT_EQ(named(0, 8, Value{std::string{"Synthetic Watch"}}), "\"Synthetic Watch\"");
}

TEST(NamedValue, ScalesEveryElementOfAnArrayAndAddsUnitsOnce)
{
    EXPECT_EQ(named(78, 0, Value{Array{std::uint64_t{800}, Absent{}, std::uint64_t{1250}}}),
              "[0.8,-,1.25] s");
}

TEST(IsSerialNumber, RecognisesTheSerialNumberFields)
{
    EXPECT_TRUE(is_serial_number(find_field(0, 3).value_or(jolteon::profile::FieldInfo{})));
    EXPECT_TRUE(is_serial_number(find_field(23, 3).value_or(jolteon::profile::FieldInfo{})));
    EXPECT_FALSE(is_serial_number(find_field(0, 2).value_or(jolteon::profile::FieldInfo{})));
}
