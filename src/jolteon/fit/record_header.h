#pragma once

#include <cstdint>

namespace jolteon::fit
{
    enum class RecordKind : std::uint8_t
    {
        definition,
        data,
        compressed_timestamp,
    };

    struct RecordHeader
    {
        RecordKind kind{};
        std::uint8_t local_type{};
        bool has_developer_fields{};
        std::uint8_t time_offset{};

        bool operator==(const RecordHeader &) const = default;
    };

    inline constexpr std::uint8_t compressed_header_mask{0x80};
    inline constexpr std::uint8_t definition_mask{0x40};
    inline constexpr std::uint8_t developer_data_mask{0x20};
    inline constexpr std::uint8_t local_type_mask{0x0F};
    inline constexpr std::uint8_t compressed_local_type_mask{0x60};
    inline constexpr unsigned int compressed_local_type_shift{5};
    inline constexpr std::uint8_t time_offset_mask{0x1F};

    [[nodiscard]] RecordHeader parse_record_header(std::uint8_t byte);
}
