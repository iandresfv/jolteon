#pragma once

#include <expected>
#include <filesystem>
#include <string>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/library/read_file.h"

namespace jolteon::library
{
    struct FoundActivity
    {
        std::filesystem::path path{};
        activity::Activity activity{};
    };

    struct SkippedFile
    {
        std::filesystem::path path{};
        std::string message{};
    };

    struct Discovery
    {
        std::vector<FoundActivity> activities{};
        std::vector<SkippedFile> skipped{};
    };

    [[nodiscard]] std::expected<Discovery, IoError>
    find_activities(const std::filesystem::path & directory);
}
