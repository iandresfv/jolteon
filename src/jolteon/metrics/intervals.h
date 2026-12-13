#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "jolteon/activity/activity.h"

namespace jolteon::metrics
{
    struct Interval
    {
        std::size_t from{};
        std::size_t to{};
        double start_s{};
        double active_s{};

        bool operator==(const Interval &) const = default;
    };

    [[nodiscard]] std::vector<Interval> active_intervals(const activity::Activity & activity);
    [[nodiscard]] std::vector<double> active_clock(const activity::Activity & activity);
    [[nodiscard]] std::optional<double> heart_rate_at(const activity::Activity & activity,
                                                      std::size_t index);
}
