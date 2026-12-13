#include <cstddef>
#include <span>

#include <gtest/gtest.h>

#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/header.h"
#include "jolteon/support/byte_reader.h"

#include "support/bytes.h"
#include "support/fit_builder.h"

using jolteon::fit::DecodeError;
using jolteon::fit::DecodeErrorCode;
using jolteon::fit::parse_header;
using jolteon::support::ByteReader;
using jolteon::test::bytes;
using jolteon::test::FitBuilder;

namespace
{
    DecodeError error(DecodeErrorCode code, std::size_t offset)
    {
        return DecodeError{.code = code, .offset = offset};
    }
}

TEST(ParseHeader, ReadsAFourteenByteHeader)
{
    const auto file = FitBuilder{}.raw(bytes({0x01, 0x02, 0x03})).build();
    ByteReader reader{file};
    const auto header = parse_header(reader);
    ASSERT_TRUE(header.has_value());
    EXPECT_EQ(header->header_size, 14);
    EXPECT_EQ(header->protocol_version, 0x20);
    EXPECT_EQ(header->profile_version, 21223);
    EXPECT_EQ(header->data_size, 3U);
    EXPECT_TRUE(header->has_crc);
    EXPECT_NE(header->crc, 0);
    EXPECT_EQ(reader.position(), 14U);
}

TEST(ParseHeader, ReadsATwelveByteHeaderWithoutACrc)
{
    const auto file = FitBuilder{}.with_header_size(12).build();
    ByteReader reader{file};
    const auto header = parse_header(reader);
    ASSERT_TRUE(header.has_value());
    EXPECT_EQ(header->header_size, 12);
    EXPECT_FALSE(header->has_crc);
    EXPECT_EQ(reader.position(), 12U);
}

TEST(ParseHeader, AcceptsAHeaderCrcOfZeroAsNotComputed)
{
    const auto file = FitBuilder{}.with_header_crc(0x0000).build();
    ByteReader reader{file};
    const auto header = parse_header(reader);
    ASSERT_TRUE(header.has_value());
    EXPECT_EQ(header->crc, 0);
}

TEST(ParseHeader, RejectsAHeaderCrcThatDoesNotMatch)
{
    const auto file = FitBuilder{}.with_header_crc(0x1234).build();
    ByteReader reader{file};
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::header_crc_mismatch, 12));
}

TEST(ParseHeader, RejectsBytesWithoutTheSignature)
{
    auto file = FitBuilder{}.build();
    file[9] = std::byte{'X'};
    ByteReader reader{file};
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::not_fit, 8));
}

TEST(ParseHeader, RejectsAHeaderSizeOtherThanTwelveOrFourteen)
{
    const auto file = FitBuilder{}.with_header_size(13).build();
    ByteReader reader{file};
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::unsupported_header_size, 0));
}

TEST(ParseHeader, RejectsAnInputShorterThanTwelveBytes)
{
    const auto file = FitBuilder{}.build();
    ByteReader reader{std::span{file}.first(11)};
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::truncated_header, 0));
}

TEST(ParseHeader, RejectsAFourteenByteHeaderCutAfterTwelve)
{
    const auto file = FitBuilder{}.build();
    ByteReader reader{std::span{file}.first(13)};
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::truncated_header, 0));
}

TEST(ParseHeader, RejectsADataSizeLargerThanTheInput)
{
    const auto file = FitBuilder{}.raw(bytes({0x01, 0x02})).with_data_size(3).build();
    ByteReader reader{file};
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::truncated_data, file.size()));
}

TEST(ParseHeader, RejectsAFileThatClaimsFourGigabytesBeforeReadingIt)
{
    const auto file = FitBuilder{}.with_data_size(0xFFFFFFF0U).build();
    ByteReader reader{file};
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::truncated_data, file.size()));
}

TEST(ParseHeader, RejectsAFileWithoutRoomForItsCrc)
{
    const auto file = FitBuilder{}.raw(bytes({0x01, 0x02})).build();
    ByteReader reader{std::span{file}.first(file.size() - 1)};
    EXPECT_EQ(parse_header(reader).error(),
              error(DecodeErrorCode::truncated_data, file.size() - 1));
}

TEST(ParseHeader, DoesNotMoveTheReaderOnFailure)
{
    const auto file = FitBuilder{}.with_header_crc(0x1234).build();
    ByteReader reader{file};
    EXPECT_FALSE(parse_header(reader).has_value());
    EXPECT_EQ(reader.position(), 0U);
}

TEST(ParseHeader, ReportsOffsetsFromTheStartOfTheInput)
{
    auto input = bytes({0xAA, 0xBB, 0xCC});
    const auto file = FitBuilder{}.with_header_crc(0x1234).build();
    input.insert(input.end(), file.begin(), file.end());
    ByteReader reader{input};
    ASSERT_TRUE(reader.skip(3).has_value());
    EXPECT_EQ(parse_header(reader).error(), error(DecodeErrorCode::header_crc_mismatch, 15));
}

TEST(DescribeDecodeError, NamesTheCodeAndTheOffset)
{
    EXPECT_EQ(
        describe(error(DecodeErrorCode::file_crc_mismatch, 42)),
        "file_crc_mismatch at byte 42: the file CRC does not match the header and data bytes");
}
