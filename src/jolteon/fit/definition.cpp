#include "jolteon/fit/definition.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <ranges>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/record_header.h"
#include "jolteon/support/byte_reader.h"

namespace jolteon::fit
{
    namespace
    {
        using support::Endian;

        constexpr std::uint8_t little_endian_architecture{0};
        constexpr std::size_t base_type_position{2};
    }

    std::size_t message_size(const Definition & definition)
    {
        const auto field_bytes = std::ranges::fold_left(
            definition.fields | std::views::transform(&FieldDefinition::size), std::size_t{0},
            std::plus{});
        return std::ranges::fold_left(definition.developer_fields |
                                          std::views::transform(&DeveloperFieldDefinition::size),
                                      field_bytes, std::plus{});
    }

    std::expected<Definition, DecodeError> parse_definition(support::ByteReader & reader,
                                                            const RecordHeader & header,
                                                            std::size_t record_offset)
    {
        const DecodeError truncated{.code = DecodeErrorCode::truncated_record,
                                    .offset = record_offset};
        const auto next_byte = [&reader]() { return reader.read<std::uint8_t>(Endian::little); };

        const auto reserved = next_byte();
        const auto architecture = next_byte();
        if(!reserved.has_value() || !architecture.has_value())
        {
            return std::unexpected{truncated};
        }

        Definition definition{};
        definition.architecture =
            *architecture == little_endian_architecture ? Endian::little : Endian::big;
        const auto global_number = reader.read<std::uint16_t>(definition.architecture);
        const auto field_count = next_byte();
        if(!global_number.has_value() || !field_count.has_value())
        {
            return std::unexpected{truncated};
        }
        definition.global_number = *global_number;

        definition.fields.reserve(*field_count);
        for(std::uint8_t index{0}; index < *field_count; ++index)
        {
            const auto field_offset = reader.position();
            const auto number = next_byte();
            const auto size = next_byte();
            const auto base_type_byte = next_byte();
            if(!number.has_value() || !size.has_value() || !base_type_byte.has_value())
            {
                return std::unexpected{truncated};
            }
            const auto base_type = find_base_type(*base_type_byte);
            if(!base_type.has_value())
            {
                return std::unexpected{DecodeError{.code = DecodeErrorCode::unknown_base_type,
                                                   .offset = field_offset + base_type_position}};
            }
            definition.fields.push_back(
                FieldDefinition{.number = *number, .size = *size, .base_type = base_type->type});
        }

        if(!header.has_developer_fields)
        {
            return definition;
        }
        const auto developer_count = next_byte();
        if(!developer_count.has_value())
        {
            return std::unexpected{truncated};
        }
        definition.developer_fields.reserve(*developer_count);
        for(std::uint8_t index{0}; index < *developer_count; ++index)
        {
            const auto number = next_byte();
            const auto size = next_byte();
            const auto developer_index = next_byte();
            if(!number.has_value() || !size.has_value() || !developer_index.has_value())
            {
                return std::unexpected{truncated};
            }
            definition.developer_fields.push_back(DeveloperFieldDefinition{
                .number = *number, .size = *size, .developer_index = *developer_index});
        }
        return definition;
    }
}
