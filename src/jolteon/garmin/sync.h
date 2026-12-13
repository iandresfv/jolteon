#pragma once

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "jolteon/garmin/personal_api.h"
#include "jolteon/library/activity_library.h"

namespace jolteon::garmin
{
    inline constexpr std::size_t default_sync_limit{20};
    inline constexpr std::size_t default_page_size{20};
    inline constexpr std::chrono::milliseconds default_pause{1000};

    struct SyncOptions
    {
        std::size_t limit{default_sync_limit};
        std::size_t page_size{default_page_size};
        bool full{};
        std::optional<std::chrono::sys_days> since{};
        std::chrono::milliseconds pause{default_pause};
    };

    struct SyncReport
    {
        std::vector<std::filesystem::path> stored{};
        std::size_t already_present{};
        std::vector<std::string> rejected{};
        std::optional<std::string> stopped_by{};
    };

    using Wait = std::function<void(std::chrono::milliseconds)>;

    [[nodiscard]] SyncReport sync(PersonalApi & api, library::ActivityLibrary & library,
                                  const SyncOptions & options, const Wait & wait);
}
