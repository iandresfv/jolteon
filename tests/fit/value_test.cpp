#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/value.h"
#include "jolteon/support/byte_reader.h"

#include "support/bytes.h"

using jolteon::fit::Absent;
using jolteon::fit::Array;
using jolteon::fit::BaseType;
using jolteon::fit::Bytes;
using jolteon::fit::format_value;
using jolteon::fit::Value;
using jolteon::support::ByteReader;
using jolteon::support::Endian;
using jolteon::test::bytes;

namespace
{
    Value read(const std::vector<std::byte> & raw, BaseType type, Endian order = Endian::little)
    {
        ByteReader reader{raw};
        const auto value =
            jolteon::fit::read_value(reader, type, static_cast<std::uint8_t>(raw.size()), order);
        EXPECT_TRUE(value.has_value());
        EXPECT_EQ(reader.remaining(), 0U);
        return value.value_or(Value{Absent{}});
    }

    Value signed_value(std::int64_t number)
    {
        return Value{number};
    }

    Value unsigned_value(std::uint64_t number)
    {
        return Value{number};
    }

    const Value absent{Absent{}};
}

TEST(ReadValue, ReadsAnEnum)
{
    EXPECT_EQ(read(bytes({0x03}), BaseType::enumeration), unsigned_value(3));
    EXPECT_EQ(read(bytes({0xFF}), BaseType::enumeration), absent);
}

TEST(ReadValue, ReadsASint8)
{
    EXPECT_EQ(read(bytes({0xFE}), BaseType::sint8), signed_value(-2));
    EXPECT_EQ(read(bytes({0x7F}), BaseType::sint8), absent);
}

TEST(ReadValue, ReadsAUint8)
{
    EXPECT_EQ(read(bytes({0xC8}), BaseType::uint8), unsigned_value(200));
    EXPECT_EQ(read(bytes({0xFF}), BaseType::uint8), absent);
}

TEST(ReadValue, ReadsASint16InBothByteOrders)
{
    EXPECT_EQ(read(bytes({0xD4, 0xFE}), BaseType::sint16), signed_value(-300));
    EXPECT_EQ(read(bytes({0xFE, 0xD4}), BaseType::sint16, Endian::big), signed_value(-300));
    EXPECT_EQ(read(bytes({0xFF, 0x7F}), BaseType::sint16), absent);
}

TEST(ReadValue, ReadsAUint16InBothByteOrders)
{
    EXPECT_EQ(read(bytes({0x34, 0x12}), BaseType::uint16), unsigned_value(0x1234));
    EXPECT_EQ(read(bytes({0x12, 0x34}), BaseType::uint16, Endian::big), unsigned_value(0x1234));
    EXPECT_EQ(read(bytes({0xFF, 0xFF}), BaseType::uint16), absent);
}

TEST(ReadValue, ReadsASint32)
{
    EXPECT_EQ(read(bytes({0x60, 0x79, 0xFE, 0xFF}), BaseType::sint32), signed_value(-100000));
    EXPECT_EQ(read(bytes({0xFF, 0xFF, 0xFF, 0x7F}), BaseType::sint32), absent);
}

TEST(ReadValue, ReadsAUint32)
{
    EXPECT_EQ(read(bytes({0x00, 0xE1, 0xF5, 0x05}), BaseType::uint32), unsigned_value(100000000));
    EXPECT_EQ(read(bytes({0xFF, 0xFF, 0xFF, 0xFF}), BaseType::uint32), absent);
}

TEST(ReadValue, ReadsAStringUpToItsTrailingNulls)
{
    EXPECT_EQ(read(bytes({'r', 'u', 'n', 0x00, 0x00}), BaseType::string),
              Value{std::string{"run"}});
}

TEST(ReadValue, ReadsAStringOfOnlyNullsAsAbsent)
{
    EXPECT_EQ(read(bytes({0x00, 0x00, 0x00}), BaseType::string), absent);
}

TEST(ReadValue, SplitsAStringFieldAtInnerNulls)
{
    const Array parts{std::string{"a"}, std::string{"bc"}};
    EXPECT_EQ(read(bytes({'a', 0x00, 'b', 'c', 0x00}), BaseType::string), Value{parts});
}

TEST(ReadValue, ReadsAFloat32)
{
    EXPECT_EQ(read(bytes({0x00, 0x00, 0xC0, 0x3F}), BaseType::float32), Value{1.5});
    EXPECT_EQ(read(bytes({0xFF, 0xFF, 0xFF, 0xFF}), BaseType::float32), absent);
}

TEST(ReadValue, ReadsAnyFloatNanAsAbsent)
{
    EXPECT_EQ(read(bytes({0x00, 0x00, 0xC0, 0x7F}), BaseType::float32), absent);
}

TEST(ReadValue, ReadsAFloat64InBothByteOrders)
{
    EXPECT_EQ(read(bytes({0, 0, 0, 0, 0, 0, 0xF8, 0x3F}), BaseType::float64), Value{1.5});
    EXPECT_EQ(read(bytes({0x3F, 0xF8, 0, 0, 0, 0, 0, 0}), BaseType::float64, Endian::big),
              Value{1.5});
    EXPECT_EQ(read(bytes({0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}), BaseType::float64),
              absent);
}

TEST(ReadValue, ReadsTheZeroInvalidTypes)
{
    EXPECT_EQ(read(bytes({0x00}), BaseType::uint8z), absent);
    EXPECT_EQ(read(bytes({0x01}), BaseType::uint8z), unsigned_value(1));
    EXPECT_EQ(read(bytes({0x00, 0x00}), BaseType::uint16z), absent);
    EXPECT_EQ(read(bytes({0xFF, 0xFF}), BaseType::uint16z), unsigned_value(0xFFFF));
    EXPECT_EQ(read(bytes({0x00, 0x00, 0x00, 0x00}), BaseType::uint32z), absent);
    EXPECT_EQ(read(bytes({0x39, 0x30, 0x00, 0x00}), BaseType::uint32z), unsigned_value(12345));
    EXPECT_EQ(read(bytes({0, 0, 0, 0, 0, 0, 0, 0}), BaseType::uint64z), absent);
    EXPECT_EQ(read(bytes({1, 0, 0, 0, 0, 0, 0, 0}), BaseType::uint64z), unsigned_value(1));
}

TEST(ReadValue, ReadsBytesAsTheyAre)
{
    EXPECT_EQ(read(bytes({0x01, 0xFF}), BaseType::byte), Value{Bytes{bytes({0x01, 0xFF})}});
}

TEST(ReadValue, ReadsBytesThatAreAllInvalidAsAbsent)
{
    EXPECT_EQ(read(bytes({0xFF, 0xFF}), BaseType::byte), absent);
    EXPECT_EQ(read(bytes({0xFF}), BaseType::byte), absent);
}

TEST(ReadValue, ReadsSixtyFourBitIntegers)
{
    EXPECT_EQ(read(bytes({0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}), BaseType::sint64),
              signed_value(-2));
    EXPECT_EQ(read(bytes({0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F}), BaseType::sint64),
              absent);
    EXPECT_EQ(read(bytes({0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}), BaseType::uint64),
              unsigned_value(std::numeric_limits<std::uint64_t>::max() - 1));
    EXPECT_EQ(read(bytes({0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}), BaseType::uint64),
              absent);
}

TEST(ReadValue, ReadsSeveralElementsAsAnArray)
{
    const Array expected{std::uint64_t{1}, std::uint64_t{2}, std::uint64_t{3}};
    EXPECT_EQ(read(bytes({0x01, 0x00, 0x02, 0x00, 0x03, 0x00}), BaseType::uint16), Value{expected});
}

TEST(ReadValue, KeepsInvalidElementsOfAnArrayAsAbsent)
{
    const Array expected{std::uint64_t{1}, Absent{}, std::uint64_t{3}};
    EXPECT_EQ(read(bytes({0x01, 0xFF, 0x03}), BaseType::uint8), Value{expected});
}

TEST(ReadValue, ReadsAnArrayOfOnlyInvalidElementsAsAbsent)
{
    EXPECT_EQ(read(bytes({0xFF, 0xFF, 0xFF, 0xFF}), BaseType::uint16), absent);
}

TEST(ReadValue, ReadsASizeThatIsNotAMultipleOfTheTypeAsBytes)
{
    const Array expected{std::uint64_t{0x01}, std::uint64_t{0x02}, std::uint64_t{0x03}};
    EXPECT_EQ(read(bytes({0x01, 0x02, 0x03}), BaseType::uint16), Value{expected});
}

TEST(ReadValue, ReadsAFieldOfSizeZeroAsAbsent)
{
    EXPECT_EQ(read(bytes({}), BaseType::uint32), absent);
    EXPECT_EQ(read(bytes({}), BaseType::string), absent);
}

TEST(ReadValue, RefusesAFieldLongerThanTheInput)
{
    const auto raw = bytes({0x01, 0x02});
    ByteReader reader{raw};
    EXPECT_FALSE(jolteon::fit::read_value(reader, BaseType::uint32, 4, Endian::little).has_value());
    EXPECT_EQ(reader.position(), 0U);
}

TEST(FormatValue, WritesEveryAlternative)
{
    EXPECT_EQ(format_value(absent), "-");
    EXPECT_EQ(format_value(signed_value(-42)), "-42");
    EXPECT_EQ(format_value(unsigned_value(42)), "42");
    EXPECT_EQ(format_value(Value{1.5}), "1.5");
    EXPECT_EQ(format_value(Value{std::string{"say \"hi\"\n"}}), R"("say \"hi\"\x0a")");
    EXPECT_EQ(format_value(Value{Bytes{bytes({0x0A, 0xFF})}}), "0x0aff");
    EXPECT_EQ(format_value(Value{Array{std::uint64_t{1}, Absent{}, std::int64_t{-3}}}), "[1,-,-3]");
}

TEST(CanonicalValue, WritesFloatsWithSeventeenSignificantDigits)
{
    EXPECT_EQ(jolteon::fit::canonical_value(Value{0.1}), "0.10000000000000001");
    EXPECT_EQ(jolteon::fit::canonical_value(Value{1.5}), "1.5");
    EXPECT_EQ(jolteon::fit::canonical_value(Value{Array{0.25, Absent{}}}), "[0.25,-]");
}

TEST(CanonicalValue, WritesEverythingElseAsTheDumpDoes)
{
    EXPECT_EQ(jolteon::fit::canonical_value(unsigned_value(7)), "7");
    EXPECT_EQ(jolteon::fit::canonical_value(Value{std::string{"a|b"}}), R"("a|b")");
}

TEST(EscapeText, KeepsValidUtf8AndEscapesControlCharacters)
{
    EXPECT_EQ(jolteon::fit::escape_text("caf\xc3\xa9 \xf0\x9f\x8f\x83"),
              "caf\xc3\xa9 \xf0\x9f\x8f\x83");
    EXPECT_EQ(jolteon::fit::escape_text("a\x01\x7f\"\\"), "a\\x01\\x7f\\\"\\\\");
}

TEST(EscapeText, EscapesEveryByteThatIsNotPartOfValidUtf8)
{
    EXPECT_EQ(jolteon::fit::escape_text("ab\xff"), "ab\\xff");
    EXPECT_EQ(jolteon::fit::escape_text("\xe2\x82"), "\\xe2\\x82");
    EXPECT_EQ(jolteon::fit::escape_text("\xc0\xaf"), "\\xc0\\xaf");
    EXPECT_EQ(jolteon::fit::escape_text("\xed\xa0\x80"), "\\xed\\xa0\\x80");
    EXPECT_EQ(jolteon::fit::escape_text("\xf4\x90\x80\x80"), "\\xf4\\x90\\x80\\x80");
    EXPECT_EQ(jolteon::fit::escape_text("\x80\xc3\xa9"), "\\x80\xc3\xa9");
}

TEST(FormatValue, PrintsAStringWithInvalidBytesAsValidUtf8)
{
    EXPECT_EQ(format_value(Value{std::string{"run\xc3"}}), "\"run\\xc3\"");
}
