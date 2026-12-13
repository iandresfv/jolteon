#pragma once

#include <expected>
#include <filesystem>
#include <string>

#include "jolteon/activity/activity.h"

namespace jolteon::cli
{
    [[nodiscard]] std::expected<activity::Activity, std::string>
    load_activity(const std::filesystem::path & path);
}
