#include <gtest/gtest.h>

#include "jolteon/fit/record_header.h"

using jolteon::fit::parse_record_header;
using jolteon::fit::RecordHeader;
using jolteon::fit::RecordKind;

TEST(ParseRecordHeader, ReadsADefinition)
{
    EXPECT_EQ(parse_record_header(0x40), (RecordHeader{.kind = RecordKind::definition,
                                                       .local_type = 0,
                                                       .has_developer_fields = false,
                                                       .time_offset = 0}));
}

TEST(ParseRecordHeader, ReadsADefinitionWithDeveloperFields)
{
    EXPECT_EQ(parse_record_header(0x6F), (RecordHeader{.kind = RecordKind::definition,
                                                       .local_type = 15,
                                                       .has_developer_fields = true,
                                                       .time_offset = 0}));
}

TEST(ParseRecordHeader, ReadsADataMessage)
{
    EXPECT_EQ(parse_record_header(0x05), (RecordHeader{.kind = RecordKind::data,
                                                       .local_type = 5,
                                                       .has_developer_fields = false,
                                                       .time_offset = 0}));
}

TEST(ParseRecordHeader, IgnoresTheDeveloperBitOfADataMessage)
{
    EXPECT_FALSE(parse_record_header(0x25).has_developer_fields);
    EXPECT_EQ(parse_record_header(0x25).kind, RecordKind::data);
}

TEST(ParseRecordHeader, IgnoresTheReservedBit)
{
    EXPECT_EQ(parse_record_header(0x1F).local_type, 15);
    EXPECT_EQ(parse_record_header(0x1F).kind, RecordKind::data);
}

TEST(ParseRecordHeader, ReadsACompressedTimestampHeader)
{
    EXPECT_EQ(parse_record_header(0xA5), (RecordHeader{.kind = RecordKind::compressed_timestamp,
                                                       .local_type = 1,
                                                       .has_developer_fields = false,
                                                       .time_offset = 5}));
}

TEST(ParseRecordHeader, ReadsTheLargestCompressedLocalTypeAndOffset)
{
    EXPECT_EQ(parse_record_header(0xFF), (RecordHeader{.kind = RecordKind::compressed_timestamp,
                                                       .local_type = 3,
                                                       .has_developer_fields = false,
                                                       .time_offset = 31}));
}
