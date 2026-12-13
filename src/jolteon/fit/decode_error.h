#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace jolteon::fit
{
    enum class DecodeErrorCode : std::uint8_t
    {
        not_fit,
        truncated_header,
        unsupported_header_size,
        header_crc_mismatch,
        truncated_data,
        file_crc_mismatch,
        undefined_local_type,
        unknown_base_type,
        truncated_record,
    };

    struct DecodeError
    {
        DecodeErrorCode code{};
        std::size_t offset{};

        bool operator==(const DecodeError &) const = default;
    };

    [[nodiscard]] std::string_view name(DecodeErrorCode code);
    [[nodiscard]] std::string_view explanation(DecodeErrorCode code);
    [[nodiscard]] std::string describe(const DecodeError & error);
}
