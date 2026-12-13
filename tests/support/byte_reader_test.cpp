#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/support/byte_reader.h"

#include "support/bytes.h"

using jolteon::support::ByteReader;
using jolteon::support::Endian;
using jolteon::support::ReadError;
using jolteon::test::bytes;

TEST(ByteReader, StartsAtTheBeginningOfTheSpan)
{
    const auto input = bytes({0x01, 0x02, 0x03});
    const ByteReader reader{input};
    EXPECT_EQ(reader.position(), 0U);
    EXPECT_EQ(reader.remaining(), 3U);
}

TEST(ByteReader, RefusesToReadFromAnEmptySpan)
{
    ByteReader reader{std::span<const std::byte>{}};
    const auto value = reader.read<std::uint8_t>(Endian::little);
    ASSERT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), (ReadError{.offset = 0, .wanted = 1, .available = 0}));
}

TEST(ByteReader, ReadsZeroBytesFromAnEmptySpan)
{
    ByteReader reader{std::span<const std::byte>{}};
    const auto read = reader.read_bytes(0);
    ASSERT_TRUE(read.has_value());
    EXPECT_TRUE(read->empty());
}

TEST(ByteReader, ReadsTheLastByte)
{
    const auto input = bytes({0x01, 0x02, 0xAB});
    ByteReader reader{input};
    ASSERT_TRUE(reader.skip(2).has_value());
    const auto value = reader.read<std::uint8_t>(Endian::little);
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, 0xAB);
    EXPECT_EQ(reader.remaining(), 0U);
    EXPECT_EQ(reader.position(), 3U);
}

TEST(ByteReader, RefusesToReadOneBytePastTheEnd)
{
    const auto input = bytes({0x01, 0x02, 0x03});
    ByteReader reader{input};
    ASSERT_TRUE(reader.skip(3).has_value());
    const auto value = reader.read<std::uint8_t>(Endian::little);
    ASSERT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), (ReadError{.offset = 3, .wanted = 1, .available = 0}));
}

TEST(ByteReader, RefusesAValueThatStraddlesTheEnd)
{
    const auto input = bytes({0x01, 0x02, 0x03});
    ByteReader reader{input};
    ASSERT_TRUE(reader.skip(1).has_value());
    const auto value = reader.read<std::uint32_t>(Endian::little);
    ASSERT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), (ReadError{.offset = 1, .wanted = 4, .available = 2}));
}

TEST(ByteReader, StaysInPlaceAfterAFailedRead)
{
    const auto input = bytes({0x01, 0x02});
    ByteReader reader{input};
    EXPECT_FALSE(reader.skip(3).has_value());
    EXPECT_FALSE(reader.read_bytes(3).has_value());
    EXPECT_EQ(reader.position(), 0U);
    EXPECT_EQ(reader.remaining(), 2U);
}

TEST(ByteReader, ReadsLittleEndianIntegers)
{
    const auto input = bytes({0x34, 0x12, 0x78, 0x56, 0x34, 0x12});
    ByteReader reader{input};
    EXPECT_EQ(reader.read<std::uint16_t>(Endian::little), 0x1234);
    EXPECT_EQ(reader.read<std::uint32_t>(Endian::little), 0x12345678U);
}

TEST(ByteReader, ReadsBigEndianIntegers)
{
    const auto input = bytes({0x12, 0x34, 0x12, 0x34, 0x56, 0x78});
    ByteReader reader{input};
    EXPECT_EQ(reader.read<std::uint16_t>(Endian::big), 0x1234);
    EXPECT_EQ(reader.read<std::uint32_t>(Endian::big), 0x12345678U);
}

TEST(ByteReader, ReadsSixtyFourBitIntegersInBothOrders)
{
    const auto input = bytes({0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x01, 0x02, 0x03,
                              0x04, 0x05, 0x06, 0x07, 0x08});
    ByteReader reader{input};
    EXPECT_EQ(reader.read<std::uint64_t>(Endian::little), 0x0102030405060708ULL);
    EXPECT_EQ(reader.read<std::uint64_t>(Endian::big), 0x0102030405060708ULL);
}

TEST(ByteReader, ReadsSignedIntegersAsTwosComplement)
{
    const auto input = bytes({0xFE, 0xFF, 0xFF, 0xFE, 0x80});
    ByteReader reader{input};
    EXPECT_EQ(reader.read<std::int16_t>(Endian::little), -2);
    EXPECT_EQ(reader.read<std::int16_t>(Endian::big), -2);
    EXPECT_EQ(reader.read<std::int8_t>(Endian::big), -128);
}

TEST(ByteReader, ReadsBytesAsTheyAre)
{
    const auto input = bytes({0x2E, 0x46, 0x49, 0x54, 0x00});
    ByteReader reader{input};
    const auto read = reader.read_bytes(4);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(std::vector<std::byte>(read->begin(), read->end()), bytes({0x2E, 0x46, 0x49, 0x54}));
    EXPECT_EQ(reader.remaining(), 1U);
}

TEST(ByteReader, ReadsASectionThatKeepsAbsolutePositions)
{
    const auto input = bytes({0x00, 0x01, 0x02, 0x03, 0x04});
    ByteReader reader{input};
    ASSERT_TRUE(reader.skip(1).has_value());
    auto section = reader.read_section(2);
    ASSERT_TRUE(section.has_value());
    EXPECT_EQ(reader.position(), 3U);
    EXPECT_EQ(section->position(), 1U);
    EXPECT_EQ(section->remaining(), 2U);
    EXPECT_EQ(section->read<std::uint16_t>(Endian::big), 0x0102);
    const auto past_the_section = section->read<std::uint8_t>(Endian::little);
    ASSERT_FALSE(past_the_section.has_value());
    EXPECT_EQ(past_the_section.error(), (ReadError{.offset = 3, .wanted = 1, .available = 0}));
}

TEST(ByteReader, RefusesASectionLongerThanWhatRemains)
{
    const auto input = bytes({0x00, 0x01});
    ByteReader reader{input};
    EXPECT_FALSE(reader.read_section(3).has_value());
    EXPECT_EQ(reader.position(), 0U);
}
