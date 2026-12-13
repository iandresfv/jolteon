#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <set>
#include <span>

#include "jolteon/library/read_file.h"

namespace jolteon::library
{
    [[nodiscard]] std::filesystem::path activity_file_name(std::int64_t activity_id,
                                                           std::chrono::sys_seconds start);
    [[nodiscard]] std::optional<std::int64_t> activity_id_of(const std::filesystem::path & file);

    class ActivityLibrary
    {
    public:
        [[nodiscard]] static std::expected<ActivityLibrary, IoError>
        open(const std::filesystem::path & root);

        [[nodiscard]] bool contains(std::int64_t activity_id) const;
        [[nodiscard]] std::expected<std::filesystem::path, IoError>
        store(std::int64_t activity_id, std::chrono::sys_seconds start,
              std::span<const std::byte> bytes);

    private:
        ActivityLibrary(std::filesystem::path root, std::set<std::int64_t> ids);

        std::filesystem::path directory{};
        std::set<std::int64_t> known{};
    };
}
