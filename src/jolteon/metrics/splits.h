#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "jolteon/activity/activity.h"

namespace jolteon::metrics
{
    inline constexpr double default_split_m{1000.0};
    inline constexpr double default_climb_threshold_m{2.0};

    struct Split
    {
        std::size_t number{};
        double distance_m{};
        double active_s{};
        std::optional<double> pace_s_per_km{};
        std::optional<double> avg_heart_rate_bpm{};
        std::optional<double> elevation_change_m{};

        bool operator==(const Split &) const = default;
    };

    [[nodiscard]] std::vector<Split> splits(const activity::Activity & activity,
                                            double every_m = default_split_m);
    [[nodiscard]] std::optional<double>
    elevation_gain(const activity::Activity & activity,
                   double threshold_m = default_climb_threshold_m);
}
