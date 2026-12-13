#include <array>
#include <set>
#include <string_view>

#include <gtest/gtest.h>

#include "jolteon/fit/decode_error.h"

using jolteon::fit::DecodeErrorCode;
using jolteon::fit::explanation;
using jolteon::fit::name;

TEST(DecodeErrorCode, HasAStableNameForEveryCode)
{
    EXPECT_EQ(name(DecodeErrorCode::not_fit), "not_fit");
    EXPECT_EQ(name(DecodeErrorCode::truncated_header), "truncated_header");
    EXPECT_EQ(name(DecodeErrorCode::unsupported_header_size), "unsupported_header_size");
    EXPECT_EQ(name(DecodeErrorCode::header_crc_mismatch), "header_crc_mismatch");
    EXPECT_EQ(name(DecodeErrorCode::truncated_data), "truncated_data");
    EXPECT_EQ(name(DecodeErrorCode::file_crc_mismatch), "file_crc_mismatch");
    EXPECT_EQ(name(DecodeErrorCode::undefined_local_type), "undefined_local_type");
    EXPECT_EQ(name(DecodeErrorCode::unknown_base_type), "unknown_base_type");
    EXPECT_EQ(name(DecodeErrorCode::truncated_record), "truncated_record");
}

TEST(DecodeErrorCode, ExplainsEveryCodeDifferently)
{
    const std::array codes{
        DecodeErrorCode::not_fit,
        DecodeErrorCode::truncated_header,
        DecodeErrorCode::unsupported_header_size,
        DecodeErrorCode::header_crc_mismatch,
        DecodeErrorCode::truncated_data,
        DecodeErrorCode::file_crc_mismatch,
        DecodeErrorCode::undefined_local_type,
        DecodeErrorCode::unknown_base_type,
        DecodeErrorCode::truncated_record,
    };
    std::set<std::string_view> explanations{};
    for(const DecodeErrorCode code : codes)
    {
        EXPECT_FALSE(explanation(code).empty());
        explanations.insert(explanation(code));
    }
    EXPECT_EQ(explanations.size(), codes.size());
}
