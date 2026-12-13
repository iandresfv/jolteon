#pragma once

#include <filesystem>
#include <ostream>

#include "jolteon/activity/activity.h"

namespace jolteon::cli
{
    void print_best(const activity::Activity & activity, std::ostream & out);

    [[nodiscard]] int best(const std::filesystem::path & path, std::ostream & out,
                           std::ostream & err);
}
