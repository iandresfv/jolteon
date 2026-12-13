#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <vector>

namespace jolteon::garmin
{
    inline constexpr std::uint64_t default_max_unzipped_bytes{64ULL * 1024ULL * 1024ULL};

    struct ZipEntry
    {
        std::string name{};
        std::vector<std::byte> bytes{};

        bool operator==(const ZipEntry &) const = default;
    };

    struct ZipError
    {
        std::string reason{};

        bool operator==(const ZipError &) const = default;
    };

    [[nodiscard]] std::expected<std::vector<ZipEntry>, ZipError>
    unzip(std::span<const std::byte> archive, std::uint64_t max_bytes = default_max_unzipped_bytes);
}
