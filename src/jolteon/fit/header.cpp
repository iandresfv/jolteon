#include "jolteon/fit/header.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>

#include "jolteon/fit/decode_error.h"
#include "jolteon/support/byte_reader.h"
#include "jolteon/support/crc16.h"

namespace jolteon::fit
{
    namespace
    {
        constexpr std::array<std::byte, 4> signature{std::byte{'.'}, std::byte{'F'}, std::byte{'I'},
                                                     std::byte{'T'}};
        constexpr std::size_t signature_offset{8};
        constexpr std::size_t header_crc_offset{12};
        constexpr std::uint16_t crc_not_computed{0x0000};

        using support::Endian;

        DecodeError error_at(DecodeErrorCode code, std::size_t offset)
        {
            return DecodeError{.code = code, .offset = offset};
        }
    }

    std::expected<Header, DecodeError> parse_header(support::ByteReader & reader)
    {
        const auto start = reader.position();
        auto ahead = reader;
        const auto common = ahead.read_bytes(short_header_size);
        if(!common.has_value())
        {
            return std::unexpected{error_at(DecodeErrorCode::truncated_header, start)};
        }

        support::ByteReader fields{*common};
        Header header{};
        header.header_size = fields.read<std::uint8_t>(Endian::little).value_or(0);
        header.protocol_version = fields.read<std::uint8_t>(Endian::little).value_or(0);
        header.profile_version = fields.read<std::uint16_t>(Endian::little).value_or(0);
        header.data_size = fields.read<std::uint32_t>(Endian::little).value_or(0);
        const auto tag = fields.read_bytes(signature.size());
        if(!tag.has_value() || !std::ranges::equal(*tag, signature))
        {
            return std::unexpected{error_at(DecodeErrorCode::not_fit, start + signature_offset)};
        }

        if(header.header_size != short_header_size && header.header_size != long_header_size)
        {
            return std::unexpected{error_at(DecodeErrorCode::unsupported_header_size, start)};
        }

        if(header.header_size == long_header_size)
        {
            const auto crc = ahead.read<std::uint16_t>(Endian::little);
            if(!crc.has_value())
            {
                return std::unexpected{error_at(DecodeErrorCode::truncated_header, start)};
            }
            header.has_crc = true;
            header.crc = *crc;
            if(header.crc != crc_not_computed && header.crc != support::crc16(*common))
            {
                return std::unexpected{
                    error_at(DecodeErrorCode::header_crc_mismatch, start + header_crc_offset)};
            }
        }

        if(std::size_t{header.data_size} + file_crc_size > ahead.remaining())
        {
            return std::unexpected{
                error_at(DecodeErrorCode::truncated_data, ahead.position() + ahead.remaining())};
        }

        reader = ahead;
        return header;
    }
}
