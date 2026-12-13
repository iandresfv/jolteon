#include "jolteon/support/byte_reader.h"

#include <cstddef>
#include <expected>
#include <span>

namespace jolteon::support
{
    ByteReader::ByteReader(std::span<const std::byte> input_bytes) : bytes{input_bytes} {}

    ByteReader::ByteReader(std::span<const std::byte> input_bytes, std::size_t input_origin)
        : bytes{input_bytes}, origin{input_origin}
    {
    }

    ReadError ByteReader::shortfall(std::size_t wanted) const
    {
        return ReadError{.offset = position(), .wanted = wanted, .available = remaining()};
    }

    std::size_t ByteReader::position() const
    {
        return origin + offset;
    }

    std::size_t ByteReader::remaining() const
    {
        return bytes.size() - offset;
    }

    std::expected<void, ReadError> ByteReader::skip(std::size_t count)
    {
        if(count > remaining())
        {
            return std::unexpected{shortfall(count)};
        }
        offset += count;
        return {};
    }

    std::expected<std::span<const std::byte>, ReadError> ByteReader::read_bytes(std::size_t count)
    {
        if(count > remaining())
        {
            return std::unexpected{shortfall(count)};
        }
        const auto read = bytes.subspan(offset, count);
        offset += count;
        return read;
    }

    std::expected<ByteReader, ReadError> ByteReader::read_section(std::size_t count)
    {
        const auto start = position();
        return read_bytes(count).transform([start](std::span<const std::byte> section)
                                           { return ByteReader{section, start}; });
    }
}
