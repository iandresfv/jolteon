#include "support/fit_builder.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "jolteon/support/crc16.h"

namespace jolteon::test
{
    namespace
    {
        constexpr std::uint8_t short_header_size{12};
        constexpr unsigned int bits_per_byte{8};
        constexpr std::uint64_t byte_mask{0xFF};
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
