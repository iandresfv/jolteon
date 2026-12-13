#pragma once

#include <filesystem>
#include <ostream>

#include "jolteon/activity/activity.h"

namespace jolteon::cli
{
    void print_splits(const activity::Activity & activity, double every_m, std::ostream & out);

    [[nodiscard]] int splits(const std::filesystem::path & path, double every_m, std::ostream & out,
                             std::ostream & err);
}
