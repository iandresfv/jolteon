#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/header.h"
#include "jolteon/fit/value.h"

namespace jolteon::fit
{
    inline constexpr std::uint8_t timestamp_field{253};

    struct Field
    {
        std::uint8_t number{};
        BaseType base_type{};
        Value value{};

        bool operator==(const Field &) const = default;
    };

    struct DeveloperField
    {
        std::uint8_t number{};
        std::uint8_t developer_index{};
        Bytes bytes{};

        bool operator==(const DeveloperField &) const = default;
    };

    struct Message
    {
        std::uint16_t global_number{};
        std::uint8_t local_type{};
        std::size_t offset{};
        std::vector<Field> fields{};
        std::vector<DeveloperField> developer_fields{};

        bool operator==(const Message &) const = default;
    };

    struct File
    {
        Header header{};
        std::vector<Message> messages{};

        bool operator==(const File &) const = default;
    };

    [[nodiscard]] std::expected<std::vector<File>, DecodeError>
    decode(std::span<const std::byte> bytes);

    [[nodiscard]] const Field * find_field(const Message & message, std::uint8_t number);
}
