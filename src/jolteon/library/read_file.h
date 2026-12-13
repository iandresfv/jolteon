#pragma once

#include <cstddef>
#include <expected>
#include <filesystem>
#include <string>
#include <vector>

namespace jolteon::library
{
    struct IoError
    {
        std::string path{};
        std::string reason{};

        bool operator==(const IoError &) const = default;
    };

    [[nodiscard]] std::string describe(const IoError & error);

    [[nodiscard]] std::expected<std::vector<std::byte>, IoError>
    read_file(const std::filesystem::path & path);
}
