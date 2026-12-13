#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/fit/value.h"
#include "jolteon/support/crc16.h"

namespace
{
    constexpr std::array<std::uint8_t, 12> header_template{14, 0x20, 0xE7, 0x52, 0,   0,
                                                           0,  0,    '.',  'F',  'I', 'T'};
    constexpr std::size_t data_size_offset{4};
    constexpr unsigned int bits_per_byte{8};
    constexpr unsigned int byte_mask{0xFF};

    void append_little(std::vector<std::byte> & out, std::uint32_t value, std::size_t size)
    {
        for(std::size_t index{0}; index < size; ++index)
        {
            out.push_back(static_cast<std::byte>((value >> (bits_per_byte * index)) & byte_mask));
        }
    }

    std::vector<std::byte> as_records_of_a_valid_file(std::span<const std::byte> records)
    {
        constexpr std::size_t crc_size{2};
        std::vector<std::byte> file{};
        file.reserve(header_template.size() + crc_size + records.size() + crc_size);
        for(const std::uint8_t next : header_template)
        {
            file.push_back(std::byte{next});
        }
        const auto data_size = static_cast<std::uint32_t>(records.size());
        for(std::size_t index{0}; index < sizeof(data_size); ++index)
        {
            file.at(data_size_offset + index) =
                static_cast<std::byte>((data_size >> (bits_per_byte * index)) & byte_mask);
        }
        append_little(file, jolteon::support::crc16(file), crc_size);
        file.insert(file.end(), records.begin(), records.end());
        append_little(file, jolteon::support::crc16(file), crc_size);
        return file;
    }

    void exercise(std::span<const std::byte> input)
    {
        const auto files = jolteon::fit::decode(input);
        if(!files.has_value())
        {
            static_cast<void>(jolteon::fit::describe(files.error()));
            return;
        }
        for(const auto & file : *files)
        {
            for(const auto & message : file.messages)
            {
                for(const auto & field : message.fields)
                {
                    static_cast<void>(jolteon::fit::format_value(field.value));
                    static_cast<void>(jolteon::fit::canonical_value(field.value));
                }
            }
        }
    }
}

extern "C" int
LLVMFuzzerTestOneInput(const std::uint8_t * data, // NOLINT(readability-identifier-naming)
                       std::size_t size)
{
    const auto input = std::as_bytes(std::span{data, size});
    exercise(input);
    if(size <= std::numeric_limits<std::uint32_t>::max())
    {
        exercise(as_records_of_a_valid_file(input));
    }
    return 0;
}
