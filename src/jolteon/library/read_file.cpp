#include "jolteon/library/read_file.h"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

namespace jolteon::library
{
    std::string describe(const IoError & error)
    {
        return std::format("{}: {}", error.path, error.reason);
    }

    std::expected<std::vector<std::byte>, IoError> read_file(const std::filesystem::path & path)
    {
        std::error_code status{};
        if(!std::filesystem::is_regular_file(path, status))
        {
            return std::unexpected{IoError{
                .path = path.string(), .reason = status ? status.message() : "not a regular file"}};
        }

        std::ifstream input{path, std::ios::binary};
        if(!input)
        {
            return std::unexpected{IoError{.path = path.string(), .reason = "cannot be opened"}};
        }

        std::vector<std::byte> bytes{};
        std::ranges::transform(std::istreambuf_iterator<char>{input},
                               std::istreambuf_iterator<char>{}, std::back_inserter(bytes),
                               [](char next) { return static_cast<std::byte>(next); });
        if(input.bad())
        {
            return std::unexpected{IoError{.path = path.string(), .reason = "read failed"}};
        }
        return bytes;
    }
}
