#pragma once

#include <cstdint>
#include <optional>

#include "jolteon/activity/activity.h"

namespace jolteon::metrics
{
    struct Totals
    {
        std::optional<double> distance_m{};
        double elapsed_s{};
        double active_s{};
        std::optional<double> avg_speed_mps{};
        std::optional<double> pace_s_per_km{};
        std::optional<double> avg_heart_rate_bpm{};
        std::optional<std::uint8_t> max_heart_rate_bpm{};

        bool operator==(const Totals &) const = default;
    };

    [[nodiscard]] Totals totals(const activity::Activity & activity);
}
