#include "support/fit_builder.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <vector>

#include "jolteon/support/byte_reader.h"
#include "jolteon/support/crc16.h"

namespace jolteon::test
{
    namespace
    {
        constexpr std::uint8_t short_header_size{12};
        constexpr unsigned int bits_per_byte{8};
        constexpr std::uint64_t byte_mask{0xFF};
        constexpr unsigned int definition_flag{0x40U};
        constexpr unsigned int developer_flag{0x20U};
        constexpr unsigned int local_type_mask{0x0FU};
        constexpr unsigned int compressed_flag{0x80U};
        constexpr unsigned int compressed_local_type_mask{0x03U};
        constexpr unsigned int compressed_local_type_shift{5};
        constexpr unsigned int time_offset_mask{0x1FU};

        std::byte as_byte(unsigned int value)
        {
            return static_cast<std::byte>(value);
        }
    }

    void append_little(std::vector<std::byte> & out, std::uint64_t value, std::size_t size)
    {
        for(std::size_t index{0}; index < size; ++index)
        {
            out.push_back(static_cast<std::byte>((value >> (bits_per_byte * index)) & byte_mask));
        }
    }

    void append_big(std::vector<std::byte> & out, std::uint64_t value, std::size_t size)
    {
        for(std::size_t index{size}; index > 0; --index)
        {
            out.push_back(
                static_cast<std::byte>((value >> (bits_per_byte * (index - 1))) & byte_mask));
        }
    }

    std::vector<std::byte> little(std::uint64_t value, std::size_t size)
    {
        std::vector<std::byte> out{};
        append_little(out, value, size);
        return out;
    }

    std::vector<std::byte> big(std::uint64_t value, std::size_t size)
    {
        std::vector<std::byte> out{};
        append_big(out, value, size);
        return out;
    }

    std::vector<std::byte> concat(std::initializer_list<std::vector<std::byte>> parts)
    {
        std::vector<std::byte> out{};
        for(const auto & part : parts)
        {
            out.insert(out.end(), part.begin(), part.end());
        }
        return out;
    }

    std::vector<std::byte> definition_record(const DefinitionSpec & spec)
    {
        const bool has_developer_fields{!spec.developer_fields.empty()};
        const unsigned int header{definition_flag | (has_developer_fields ? developer_flag : 0U) |
                                  (spec.local_type & local_type_mask)};
        const bool is_little{spec.architecture == support::Endian::little};

        std::vector<std::byte> out{as_byte(header), std::byte{0}, as_byte(is_little ? 0U : 1U)};
        if(is_little)
        {
            append_little(out, spec.global_number, 2);
        }
        else
        {
            append_big(out, spec.global_number, 2);
        }
        out.push_back(as_byte(static_cast<unsigned int>(spec.fields.size())));
        for(const auto & field : spec.fields)
        {
            out.insert(out.end(),
                       {as_byte(field.number), as_byte(field.size), as_byte(field.base_type)});
        }
        if(has_developer_fields)
        {
            out.push_back(as_byte(static_cast<unsigned int>(spec.developer_fields.size())));
            for(const auto & field : spec.developer_fields)
            {
                out.insert(out.end(), {as_byte(field.number), as_byte(field.size),
                                       as_byte(field.developer_index)});
            }
        }
        return out;
    }

    FitBuilder & FitBuilder::definition(const DefinitionSpec & spec)
    {
        return raw(definition_record(spec));
    }

    FitBuilder & FitBuilder::data(std::uint8_t local_type, std::span<const std::byte> payload)
    {
        records.push_back(as_byte(local_type & local_type_mask));
        return raw(payload);
    }

    FitBuilder & FitBuilder::compressed(std::uint8_t local_type, std::uint8_t time_offset,
                                        std::span<const std::byte> payload)
    {
        const unsigned int header{
            compressed_flag |
            ((local_type & compressed_local_type_mask) << compressed_local_type_shift) |
            (time_offset & time_offset_mask)};
        records.push_back(as_byte(header));
        return raw(payload);
    }

    FitBuilder & FitBuilder::with_header_size(std::uint8_t size)
    {
        header_size = size;
        return *this;
    }

    FitBuilder & FitBuilder::with_data_size(std::uint32_t size)
    {
        declared_data_size = size;
        return *this;
    }

    FitBuilder & FitBuilder::with_header_crc(std::uint16_t crc)
    {
        declared_header_crc = crc;
        return *this;
    }

    FitBuilder & FitBuilder::raw(std::span<const std::byte> bytes)
    {
        records.insert(records.end(), bytes.begin(), bytes.end());
        return *this;
    }

    std::vector<std::byte> FitBuilder::header() const
    {
        std::vector<std::byte> out{};
        append_little(out, header_size, 1);
        append_little(out, protocol_version, 1);
        append_little(out, profile_version, 2);
        append_little(out, declared_data_size.value_or(static_cast<std::uint32_t>(records.size())),
                      4);
        for(const char letter : {'.', 'F', 'I', 'T'})
        {
            out.push_back(static_cast<std::byte>(letter));
        }
        if(header_size > short_header_size)
        {
            append_little(out, declared_header_crc.value_or(support::crc16(out)), 2);
        }
        while(out.size() < header_size)
        {
            out.push_back(std::byte{0});
        }
        return out;
    }

    std::vector<std::byte> FitBuilder::build() const
    {
        auto out = header();
        out.insert(out.end(), records.begin(), records.end());
        append_little(out, support::crc16(out), 2);
        return out;
    }
}
