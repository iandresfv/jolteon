#pragma once

#include <chrono>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <span>
#include <string>

#include "jolteon/activity/activity.h"

namespace jolteon::library
{
    [[nodiscard]] std::expected<activity::Activity, std::string>
    activity_from_bytes(std::span<const std::byte> bytes);
    [[nodiscard]] std::expected<activity::Activity, std::string>
    read_activity(const std::filesystem::path & path);
    [[nodiscard]] std::expected<std::chrono::sys_seconds, std::string>
    activity_start(std::span<const std::byte> bytes);
}
