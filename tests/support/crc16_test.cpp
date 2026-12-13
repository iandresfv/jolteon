#include <cstddef>
#include <span>
#include <string_view>

#include <gtest/gtest.h>

#include "jolteon/support/crc16.h"

#include "support/bytes.h"

using jolteon::support::crc16;
using jolteon::test::bytes;

TEST(Crc16, IsTheSeedForNoBytes)
{
    EXPECT_EQ(crc16(std::span<const std::byte>{}), 0x0000);
    EXPECT_EQ(crc16(std::span<const std::byte>{}, 0x1234), 0x1234);
}

TEST(Crc16, MatchesTheCheckValueOfCrc16Arc)
{
    constexpr std::string_view text{"123456789"};
    EXPECT_EQ(crc16(std::as_bytes(std::span{text})), 0xBB3D);
}

TEST(Crc16, MatchesAKnownFileHeader)
{
    const auto header =
        bytes({0x0E, 0x20, 0xE7, 0x52, 0x00, 0x00, 0x00, 0x00, 0x2E, 0x46, 0x49, 0x54});
    EXPECT_EQ(crc16(header), 0x6ACC);
}

TEST(Crc16, ContinuesFromASeed)
{
    constexpr std::string_view text{"123456789"};
    const auto all = std::as_bytes(std::span{text});
    const auto first = crc16(all.first(4));
    EXPECT_EQ(crc16(all.subspan(4), first), crc16(all));
}

TEST(Crc16, ChangesWhenOneBitFlips)
{
    const auto original = bytes({0x01, 0x02, 0x03, 0x04});
    const auto flipped = bytes({0x01, 0x02, 0x03, 0x05});
    EXPECT_NE(crc16(original), crc16(flipped));
}
