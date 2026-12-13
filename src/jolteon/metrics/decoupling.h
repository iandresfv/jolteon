#pragma once

#include <optional>

#include "jolteon/activity/activity.h"

namespace jolteon::metrics
{
    [[nodiscard]] std::optional<double>
    aerobic_decoupling_percent(const activity::Activity & activity);
}
