#include "jolteon/support/crc16.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace jolteon::support
{
    namespace
    {
        constexpr std::array<std::uint16_t, 16> nibble_table{
            0x0000, 0xCC01, 0xD801, 0x1400, 0xF001, 0x3C00, 0x2800, 0xE401,
            0xA001, 0x6C00, 0x7800, 0xB401, 0x5000, 0x9C01, 0x8801, 0x4400,
        };
        constexpr unsigned int nibble_mask{0x000FU};
        constexpr unsigned int nibble_bits{4U};
        constexpr unsigned int low_twelve_bits{0x0FFFU};

        std::uint16_t add_nibble(std::uint16_t crc, unsigned int nibble)
        {
            const unsigned int carried{nibble_table[crc & nibble_mask]};
            const unsigned int shifted{(crc >> nibble_bits) & low_twelve_bits};
            return static_cast<std::uint16_t>(shifted ^ carried ^
                                              nibble_table[nibble & nibble_mask]);
        }
    }

    std::uint16_t crc16(std::span<const std::byte> bytes, std::uint16_t seed)
    {
        return std::ranges::fold_left(bytes, seed,
                                      [](std::uint16_t crc, std::byte next)
                                      {
                                          const auto value = std::to_integer<unsigned int>(next);
                                          return add_nibble(add_nibble(crc, value),
                                                            value >> nibble_bits);
                                      });
    }
}
