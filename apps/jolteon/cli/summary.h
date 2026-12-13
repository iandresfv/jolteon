#pragma once

#include <filesystem>
#include <ostream>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/athlete.h"
#include "jolteon/metrics/athlete.h"

namespace jolteon::cli
{
    void print_summary(const activity::Activity & activity, const metrics::Athlete & athlete,
                       std::ostream & out);

    [[nodiscard]] int summary(const std::filesystem::path & path, const AthleteOptions & options,
                              std::ostream & out, std::ostream & err);
}
