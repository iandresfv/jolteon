#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace jolteon::support
{
    [[nodiscard]] std::uint16_t crc16(std::span<const std::byte> bytes, std::uint16_t seed = 0);
}
