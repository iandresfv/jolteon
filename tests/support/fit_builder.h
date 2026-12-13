#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <vector>

#include "jolteon/support/byte_reader.h"

namespace jolteon::test
{
    void append_little(std::vector<std::byte> & out, std::uint64_t value, std::size_t size);
    void append_big(std::vector<std::byte> & out, std::uint64_t value, std::size_t size);

    [[nodiscard]] std::vector<std::byte> little(std::uint64_t value, std::size_t size);
    [[nodiscard]] std::vector<std::byte> big(std::uint64_t value, std::size_t size);
    [[nodiscard]] std::vector<std::byte>
    concat(std::initializer_list<std::vector<std::byte>> parts);

    struct FieldSpec
    {
        std::uint8_t number{};
        std::uint8_t size{};
        std::uint8_t base_type{};
    };

    struct DeveloperFieldSpec
    {
        std::uint8_t number{};
        std::uint8_t size{};
        std::uint8_t developer_index{};
    };

    struct DefinitionSpec
    {
        std::uint8_t local_type{};
        std::uint16_t global_number{};
        std::vector<FieldSpec> fields{};
        std::vector<DeveloperFieldSpec> developer_fields{};
        support::Endian architecture{support::Endian::little};
    };

    [[nodiscard]] std::vector<std::byte> definition_record(const DefinitionSpec & spec);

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
        FitBuilder & definition(const DefinitionSpec & spec);
        FitBuilder & data(std::uint8_t local_type, std::span<const std::byte> payload);
        FitBuilder & compressed(std::uint8_t local_type, std::uint8_t time_offset,
                                std::span<const std::byte> payload);

        [[nodiscard]] std::vector<std::byte> header() const;
        [[nodiscard]] std::vector<std::byte> build() const;
    };
}
