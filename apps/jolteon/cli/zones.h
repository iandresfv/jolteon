#pragma once

#include <cstdint>
#include <filesystem>
#include <ostream>
#include <span>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/athlete.h"

namespace jolteon::cli
{
    void print_zones(const activity::Activity & activity, std::span<const std::uint8_t> upper_bpm,
                     std::ostream & out);

    [[nodiscard]] int zones(const std::filesystem::path & path, const AthleteOptions & options,
                            std::ostream & out, std::ostream & err);
}
