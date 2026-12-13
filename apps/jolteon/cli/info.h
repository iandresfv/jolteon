#pragma once

#include <filesystem>
#include <ostream>

#include "jolteon/activity/activity.h"

namespace jolteon::cli
{
    struct InfoOptions
    {
        bool show_serial{};
    };

    void print_info(const activity::Activity & activity, const InfoOptions & options,
                    std::ostream & out);

    [[nodiscard]] int info(const std::filesystem::path & path, const InfoOptions & options,
                           std::ostream & out, std::ostream & err);
}
