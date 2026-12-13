#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/fit/value.h"
#include "jolteon/support/byte_reader.h"

#include "support/bytes.h"
#include "support/fit_builder.h"

using jolteon::fit::Absent;
using jolteon::fit::BaseType;
using jolteon::fit::Bytes;
using jolteon::fit::decode;
using jolteon::fit::DecodeError;
using jolteon::fit::DecodeErrorCode;
using jolteon::fit::DeveloperField;
using jolteon::fit::Field;
using jolteon::fit::find_field;
using jolteon::fit::Message;
using jolteon::fit::Value;
using jolteon::support::Endian;
using jolteon::test::big;
using jolteon::test::bytes;
using jolteon::test::concat;
using jolteon::test::DefinitionSpec;
using jolteon::test::FitBuilder;
using jolteon::test::little;

namespace
{
    constexpr std::size_t header_size{14};

    DefinitionSpec record_definition()
    {
        return DefinitionSpec{
            .local_type = 0,
            .global_number = 20,
            .fields = {{253, 4, 0x86}, {3, 1, 0x02}, {0, 4, 0x85}},
        };
    }

    std::vector<std::byte> record_payload(std::uint32_t timestamp, std::uint8_t heart_rate,
                                          std::int32_t latitude)
    {
        return concat({little(timestamp, 4), little(heart_rate, 1),
                       little(static_cast<std::uint32_t>(latitude), 4)});
    }

    DecodeError error(DecodeErrorCode code, std::size_t offset)
    {
        return DecodeError{.code = code, .offset = offset};
    }

    Value value_of(const Message & message, std::uint8_t number)
    {
        const Field * field = find_field(message, number);
        return field == nullptr ? Value{Absent{}} : field->value;
    }

    std::vector<Message> only_file(const std::vector<std::byte> & input)
    {
        const auto files = decode(input);
        if(!files.has_value())
        {
            ADD_FAILURE() << describe(files.error());
            return {};
        }
        EXPECT_EQ(files->size(), 1U);
        return files->empty() ? std::vector<Message>{} : files->front().messages;
    }
}

TEST(Decode, ReadsAFileWithoutRecords)
{
    const auto files = decode(FitBuilder{}.build());
    ASSERT_TRUE(files.has_value());
    ASSERT_EQ(files->size(), 1U);
    EXPECT_EQ(files->front().header.data_size, 0U);
    EXPECT_TRUE(files->front().messages.empty());
}

TEST(Decode, ReadsADataMessageWithItsDefinition)
{
    const auto file = FitBuilder{}
                          .definition(record_definition())
                          .data(0, record_payload(1000, 142, -123456))
                          .build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 1U);
    const Message & message = messages.front();
    EXPECT_EQ(message.global_number, 20);
    EXPECT_EQ(message.local_type, 0);
    EXPECT_EQ(message.offset, header_size + 15);
    EXPECT_EQ(message.fields,
              (std::vector<Field>{
                  {.number = 253, .base_type = BaseType::uint32, .value = std::uint64_t{1000}},
                  {.number = 3, .base_type = BaseType::uint8, .value = std::uint64_t{142}},
                  {.number = 0, .base_type = BaseType::sint32, .value = std::int64_t{-123456}}}));
}

TEST(Decode, ReadsABigEndianDataMessage)
{
    const auto file = FitBuilder{}
                          .definition({.local_type = 1,
                                       .global_number = 20,
                                       .fields = {{253, 4, 0x86}, {2, 2, 0x84}},
                                       .architecture = Endian::big})
                          .data(1, concat({big(1000, 4), big(2600, 2)}))
                          .build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 1U);
    EXPECT_EQ(value_of(messages.front(), 253), Value{std::uint64_t{1000}});
    EXPECT_EQ(value_of(messages.front(), 2), Value{std::uint64_t{2600}});
}

TEST(Decode, KeepsInvalidValuesAsAbsentFields)
{
    const auto file =
        FitBuilder{}.definition(record_definition()).data(0, record_payload(1000, 0xFF, 5)).build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 1U);
    ASSERT_NE(find_field(messages.front(), 3), nullptr);
    EXPECT_EQ(value_of(messages.front(), 3), Value{Absent{}});
}

TEST(Decode, FollowsARedefinitionOfALocalType)
{
    const auto file =
        FitBuilder{}
            .definition(record_definition())
            .data(0, record_payload(1000, 140, 1))
            .definition({.local_type = 0, .global_number = 19, .fields = {{254, 2, 0x84}}})
            .data(0, little(7, 2))
            .build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 2U);
    EXPECT_EQ(messages.at(0).global_number, 20);
    EXPECT_EQ(messages.at(1).global_number, 19);
    EXPECT_EQ(value_of(messages.at(1), 254), Value{std::uint64_t{7}});
}

TEST(Decode, KeepsMessagesTheTablesDoNotKnow)
{
    const auto file =
        FitBuilder{}
            .definition({.local_type = 5, .global_number = 0xFF00, .fields = {{42, 2, 0x84}}})
            .data(5, little(0xBEEF, 2))
            .build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 1U);
    EXPECT_EQ(messages.front().global_number, 0xFF00);
    EXPECT_EQ(value_of(messages.front(), 42), Value{std::uint64_t{0xBEEF}});
}

TEST(Decode, KeepsDeveloperBytesRaw)
{
    const auto file = FitBuilder{}
                          .definition({.local_type = 0,
                                       .global_number = 20,
                                       .fields = {{3, 1, 0x02}},
                                       .developer_fields = {{7, 3, 1}}})
                          .data(0, bytes({150, 0xAA, 0xBB, 0xCC}))
                          .build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 1U);
    EXPECT_EQ(value_of(messages.front(), 3), Value{std::uint64_t{150}});
    EXPECT_EQ(messages.front().developer_fields,
              (std::vector<DeveloperField>{
                  {.number = 7, .developer_index = 1, .bytes = bytes({0xAA, 0xBB, 0xCC})}}));
}

TEST(Decode, RebuildsCompressedTimestampsFromTheLastFullOne)
{
    const DefinitionSpec heart_rate_only{
        .local_type = 1, .global_number = 20, .fields = {{3, 1, 0x02}}};
    const auto file = FitBuilder{}
                          .definition(record_definition())
                          .definition(heart_rate_only)
                          .data(0, record_payload(1000, 140, 1))
                          .compressed(1, 10, little(141, 1))
                          .compressed(1, 3, little(142, 1))
                          .build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 3U);
    EXPECT_EQ(value_of(messages.at(1), 253), Value{std::uint64_t{1002}});
    EXPECT_EQ(value_of(messages.at(1), 3), Value{std::uint64_t{141}});
    EXPECT_EQ(value_of(messages.at(2), 253), Value{std::uint64_t{1027}});
}

TEST(Decode, LeavesACompressedTimestampOutWithoutAFullOneBeforeIt)
{
    const auto file =
        FitBuilder{}
            .definition({.local_type = 1, .global_number = 20, .fields = {{3, 1, 0x02}}})
            .compressed(1, 10, little(141, 1))
            .build();
    const auto messages = only_file(file);
    ASSERT_EQ(messages.size(), 1U);
    EXPECT_EQ(find_field(messages.front(), 253), nullptr);
}

TEST(Decode, ReadsChainedFiles)
{
    const auto first =
        FitBuilder{}.definition(record_definition()).data(0, record_payload(1, 2, 3)).build();
    const auto second = FitBuilder{}.with_header_size(12).build();
    const auto files = decode(concat({first, second}));
    ASSERT_TRUE(files.has_value());
    ASSERT_EQ(files->size(), 2U);
    EXPECT_EQ(files->at(0).messages.size(), 1U);
    EXPECT_EQ(files->at(1).header.header_size, 12);
}

TEST(Decode, StartsEachChainedFileWithoutDefinitions)
{
    const auto first = FitBuilder{}.definition(record_definition()).build();
    const auto second = FitBuilder{}.data(0, record_payload(1, 2, 3)).build();
    const auto files = decode(concat({first, second}));
    ASSERT_FALSE(files.has_value());
    EXPECT_EQ(files.error(),
              error(DecodeErrorCode::undefined_local_type, first.size() + header_size));
}

TEST(DecodeErrors, ReportsNotFit)
{
    auto file = FitBuilder{}.build();
    file[8] = std::byte{'x'};
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::not_fit, 8));
}

TEST(DecodeErrors, ReportsAnEmptyInputAsATruncatedHeader)
{
    EXPECT_EQ(decode(std::span<const std::byte>{}).error(),
              error(DecodeErrorCode::truncated_header, 0));
}

TEST(DecodeErrors, ReportsAnUnsupportedHeaderSize)
{
    const auto file = FitBuilder{}.with_header_size(16).build();
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::unsupported_header_size, 0));
}

TEST(DecodeErrors, ReportsAHeaderCrcMismatch)
{
    const auto file = FitBuilder{}.with_header_crc(0xBEEF).build();
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::header_crc_mismatch, 12));
}

TEST(DecodeErrors, ReportsTruncatedData)
{
    const auto file =
        FitBuilder{}.definition(record_definition()).data(0, record_payload(1, 2, 3)).build();
    const auto cut = std::span{file}.first(file.size() - 5);
    EXPECT_EQ(decode(cut).error(), error(DecodeErrorCode::truncated_data, cut.size()));
}

TEST(DecodeErrors, ReportsAFileCrcMismatchAtTheCrc)
{
    auto file =
        FitBuilder{}.definition(record_definition()).data(0, record_payload(1, 2, 3)).build();
    file[header_size + 20] ^= std::byte{0x01};
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::file_crc_mismatch, file.size() - 2));
}

TEST(DecodeErrors, ReportsAnUndefinedLocalTypeAtItsRecord)
{
    const auto file = FitBuilder{}.definition(record_definition()).data(3, bytes({0x01})).build();
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::undefined_local_type, header_size + 15));
}

TEST(DecodeErrors, ReportsAnUndefinedLocalTypeBehindACompressedHeader)
{
    const auto file = FitBuilder{}.compressed(2, 1, bytes({0x01})).build();
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::undefined_local_type, header_size));
}

TEST(DecodeErrors, ReportsAnUnknownBaseType)
{
    const auto file =
        FitBuilder{}
            .definition({.local_type = 0, .global_number = 20, .fields = {{3, 1, 0x1E}}})
            .build();
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::unknown_base_type, header_size + 8));
}

TEST(DecodeErrors, ReportsADataMessageLongerThanTheDataSection)
{
    const auto file = FitBuilder{}.definition(record_definition()).data(0, little(1000, 4)).build();
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::truncated_record, header_size + 15));
}

TEST(DecodeErrors, ReportsADefinitionLongerThanTheDataSection)
{
    auto definition = jolteon::test::definition_record(record_definition());
    definition.resize(definition.size() - 2);
    const auto file = FitBuilder{}.raw(definition).build();
    EXPECT_EQ(decode(file).error(), error(DecodeErrorCode::truncated_record, header_size));
}

TEST(DecodeErrors, ReportsTheErrorOfTheSecondChainedFileAtItsAbsoluteOffset)
{
    const auto first = FitBuilder{}.build();
    const auto second = FitBuilder{}.with_header_crc(0xBEEF).build();
    EXPECT_EQ(decode(concat({first, second})).error(),
              error(DecodeErrorCode::header_crc_mismatch, first.size() + 12));
}

TEST(DecodeErrors, ReportsTrailingBytesThatAreNotAFile)
{
    const auto file = FitBuilder{}.build();
    EXPECT_EQ(decode(concat({file, bytes({0x00, 0x00})})).error(),
              error(DecodeErrorCode::truncated_header, file.size()));
}
