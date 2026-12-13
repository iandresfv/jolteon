#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/definition.h"
#include "jolteon/fit/record_header.h"
#include "jolteon/support/byte_reader.h"

#include "support/fit_builder.h"

using jolteon::fit::BaseType;
using jolteon::fit::DecodeError;
using jolteon::fit::DecodeErrorCode;
using jolteon::fit::Definition;
using jolteon::fit::DeveloperFieldDefinition;
using jolteon::fit::FieldDefinition;
using jolteon::fit::message_size;
using jolteon::support::ByteReader;
using jolteon::support::Endian;
using jolteon::test::definition_record;

namespace
{
    std::expected<Definition, DecodeError> parse(const std::vector<std::byte> & record)
    {
        ByteReader reader{record};
        const auto header_byte = reader.read<std::uint8_t>(Endian::little);
        EXPECT_TRUE(header_byte.has_value());
        const auto header = jolteon::fit::parse_record_header(header_byte.value_or(0));
        return jolteon::fit::parse_definition(reader, header, 0);
    }
}

TEST(ParseDefinition, ReadsALittleEndianDefinition)
{
    const auto record = definition_record(
        {.local_type = 0, .global_number = 20, .fields = {{253, 4, 0x86}, {3, 1, 0x02}}});
    const auto definition = parse(record);
    ASSERT_TRUE(definition.has_value());
    EXPECT_EQ(definition->architecture, Endian::little);
    EXPECT_EQ(definition->global_number, 20);
    EXPECT_EQ(definition->fields, (std::vector<FieldDefinition>{
                                      {.number = 253, .size = 4, .base_type = BaseType::uint32},
                                      {.number = 3, .size = 1, .base_type = BaseType::uint8}}));
    EXPECT_TRUE(definition->developer_fields.empty());
}

TEST(ParseDefinition, ReadsTheGlobalNumberInBigEndianArchitecture)
{
    const auto record = definition_record({.local_type = 2,
                                           .global_number = 0x0102,
                                           .fields = {{0, 2, 0x84}},
                                           .architecture = Endian::big});
    const auto definition = parse(record);
    ASSERT_TRUE(definition.has_value());
    EXPECT_EQ(definition->architecture, Endian::big);
    EXPECT_EQ(definition->global_number, 0x0102);
}

TEST(ParseDefinition, ReadsDeveloperFieldDefinitions)
{
    const auto record = definition_record({.local_type = 1,
                                           .global_number = 20,
                                           .fields = {{3, 1, 0x02}},
                                           .developer_fields = {{0, 4, 0}, {1, 2, 1}}});
    const auto definition = parse(record);
    ASSERT_TRUE(definition.has_value());
    EXPECT_EQ(definition->developer_fields, (std::vector<DeveloperFieldDefinition>{
                                                {.number = 0, .size = 4, .developer_index = 0},
                                                {.number = 1, .size = 2, .developer_index = 1}}));
    EXPECT_EQ(message_size(*definition), 7U);
}

TEST(ParseDefinition, ReadsADefinitionWithoutFields)
{
    const auto definition = parse(definition_record({.local_type = 0, .global_number = 0}));
    ASSERT_TRUE(definition.has_value());
    EXPECT_TRUE(definition->fields.empty());
    EXPECT_EQ(message_size(*definition), 0U);
}

TEST(ParseDefinition, RejectsAnUnknownBaseTypeAtItsByte)
{
    const auto record = definition_record(
        {.local_type = 0, .global_number = 20, .fields = {{3, 1, 0x02}, {4, 1, 0x11}}});
    const auto definition = parse(record);
    ASSERT_FALSE(definition.has_value());
    EXPECT_EQ(definition.error(),
              (DecodeError{.code = DecodeErrorCode::unknown_base_type, .offset = 11}));
}

TEST(ParseDefinition, RejectsADefinitionCutInsideItsFields)
{
    auto record = definition_record(
        {.local_type = 0, .global_number = 20, .fields = {{253, 4, 0x86}, {3, 1, 0x02}}});
    record.pop_back();
    const auto definition = parse(record);
    ASSERT_FALSE(definition.has_value());
    EXPECT_EQ(definition.error(),
              (DecodeError{.code = DecodeErrorCode::truncated_record, .offset = 0}));
}

TEST(ParseDefinition, RejectsADefinitionCutBeforeItsDeveloperFields)
{
    auto record = definition_record({.local_type = 0,
                                     .global_number = 20,
                                     .fields = {{3, 1, 0x02}},
                                     .developer_fields = {{0, 1, 0}}});
    record.resize(record.size() - 4);
    const auto definition = parse(record);
    ASSERT_FALSE(definition.has_value());
    EXPECT_EQ(definition.error().code, DecodeErrorCode::truncated_record);
}

TEST(ParseDefinition, RejectsADefinitionCutInsideItsFixedPart)
{
    auto record = definition_record({.local_type = 0, .global_number = 20});
    record.resize(3);
    EXPECT_EQ(parse(record).error().code, DecodeErrorCode::truncated_record);
}
