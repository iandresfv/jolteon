#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/record_header.h"
#include "jolteon/support/byte_reader.h"

namespace jolteon::fit
{
    struct FieldDefinition
    {
        std::uint8_t number{};
        std::uint8_t size{};
        BaseType base_type{};

        bool operator==(const FieldDefinition &) const = default;
    };

    struct DeveloperFieldDefinition
    {
        std::uint8_t number{};
        std::uint8_t size{};
        std::uint8_t developer_index{};

        bool operator==(const DeveloperFieldDefinition &) const = default;
    };

    struct Definition
    {
        support::Endian architecture{};
        std::uint16_t global_number{};
        std::vector<FieldDefinition> fields{};
        std::vector<DeveloperFieldDefinition> developer_fields{};

        bool operator==(const Definition &) const = default;
    };

    [[nodiscard]] std::size_t message_size(const Definition & definition);

    [[nodiscard]] std::expected<Definition, DecodeError>
    parse_definition(support::ByteReader & reader, const RecordHeader & header,
                     std::size_t record_offset);
}
