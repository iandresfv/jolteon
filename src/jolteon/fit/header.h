#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>

#include "jolteon/fit/decode_error.h"
#include "jolteon/support/byte_reader.h"

namespace jolteon::fit
{
    inline constexpr std::uint8_t short_header_size{12};
    inline constexpr std::uint8_t long_header_size{14};
    inline constexpr std::size_t file_crc_size{2};

    struct Header
    {
        std::uint8_t header_size{};
        std::uint8_t protocol_version{};
        std::uint16_t profile_version{};
        std::uint32_t data_size{};
        bool has_crc{};
        std::uint16_t crc{};

        bool operator==(const Header &) const = default;
    };

    [[nodiscard]] std::expected<Header, DecodeError> parse_header(support::ByteReader & reader);
}
