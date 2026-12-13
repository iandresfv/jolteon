#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "support/fit_builder.h"

namespace jolteon::test
{
    struct StoredEntry
    {
        std::string name{};
        std::vector<std::byte> bytes{};
    };

    inline std::uint32_t crc32_of(const std::vector<std::byte> & bytes)
    {
        std::uint32_t crc{0xFFFFFFFFU};
        for(const std::byte next : bytes)
        {
            crc ^= static_cast<std::uint32_t>(next);
            for(int bit{0}; bit < 8; ++bit)
            {
                crc = (crc & 1U) != 0 ? (crc >> 1U) ^ 0xEDB88320U : crc >> 1U;
            }
        }
        return ~crc;
    }

    inline std::vector<std::byte> name_bytes(const std::string & name)
    {
        std::vector<std::byte> bytes{};
        for(const char next : name)
        {
            bytes.push_back(static_cast<std::byte>(next));
        }
        return bytes;
    }

    inline std::vector<std::byte> stored_zip(const std::vector<StoredEntry> & entries)
    {
        std::vector<std::byte> local{};
        std::vector<std::byte> central{};
        for(const StoredEntry & entry : entries)
        {
            const std::size_t offset = local.size();
            const auto crc = crc32_of(entry.bytes);
            const auto size = entry.bytes.size();
            const auto name = name_bytes(entry.name);
            const auto common = concat({little(20, 2), little(0, 2), little(0, 2), little(0, 2),
                                        little(0x21, 2), little(crc, 4), little(size, 4),
                                        little(size, 4), little(name.size(), 2), little(0, 2)});
            local = concat({local, little(0x04034B50, 4), common, name, entry.bytes});
            central = concat({central, little(0x02014B50, 4), little(20, 2), common, little(0, 2),
                              little(0, 2), little(0, 2), little(0, 4), little(offset, 4), name});
        }
        const auto end = concat({little(0x06054B50, 4), little(0, 2), little(0, 2),
                                 little(entries.size(), 2), little(entries.size(), 2),
                                 little(central.size(), 4), little(local.size(), 4), little(0, 2)});
        return concat({local, central, end});
    }
}
