#pragma once

#include <expected>
#include <filesystem>
#include <string>

#include "jolteon/activity/activity.h"

namespace jolteon::library
{
    [[nodiscard]] std::expected<activity::Activity, std::string>
    read_activity(const std::filesystem::path & path);
}
