#pragma once

#include <optional>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/athlete.h"

namespace jolteon::metrics
{
    [[nodiscard]] std::optional<double> training_load(const activity::Activity & activity,
                                                      const Athlete & athlete);
}
