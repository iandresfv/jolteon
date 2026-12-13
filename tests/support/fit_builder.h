#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace jolteon::test
{
    void append_little(std::vector<std::byte> & out, std::uint64_t value, std::size_t size);
    void append_big(std::vector<std::byte> & out, std::uint64_t value, std::size_t size);

    class FitBuilder
    {
        std::vector<std::byte> records{};
        std::uint8_t header_size{14};
        std::uint8_t protocol_version{0x20};
        std::uint16_t profile_version{21223};
        std::optional<std::uint32_t> declared_data_size{};
        std::optional<std::uint16_t> declared_header_crc{};

    public:
        FitBuilder & with_header_size(std::uint8_t size);
        FitBuilder & with_data_size(std::uint32_t size);
        FitBuilder & with_header_crc(std::uint16_t crc);
        FitBuilder & raw(std::span<const std::byte> bytes);

        [[nodiscard]] std::vector<std::byte> header() const;
        [[nodiscard]] std::vector<std::byte> build() const;
    };
}
