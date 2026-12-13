#pragma once

#include <array>
#include <optional>
#include <string_view>
#include <vector>

#include "jolteon/activity/activity.h"

namespace jolteon::metrics
{
    struct Distance
    {
        std::string_view name{};
        double metres{};
    };

    inline constexpr std::array standard_distances{
        Distance{.name = "400 m", .metres = 400.0},
        Distance{.name = "1 km", .metres = 1000.0},
        Distance{.name = "1 mile", .metres = 1609.344},
        Distance{.name = "5 km", .metres = 5000.0},
        Distance{.name = "10 km", .metres = 10000.0},
        Distance{.name = "half marathon", .metres = 21097.5},
        Distance{.name = "marathon", .metres = 42195.0},
    };

    inline constexpr std::array peak_windows_s{60.0, 300.0, 1200.0};

    struct BestEffort
    {
        Distance distance{};
        std::optional<double> active_s{};
    };

    struct PeakAverage
    {
        double window_s{};
        std::optional<double> heart_rate_bpm{};
        std::optional<double> power_w{};

        bool operator==(const PeakAverage &) const = default;
    };

    [[nodiscard]] std::optional<double> best_effort_s(const activity::Activity & activity,
                                                      double distance_m);
    [[nodiscard]] std::vector<BestEffort> best_efforts(const activity::Activity & activity);

    [[nodiscard]] std::optional<double> peak_heart_rate_bpm(const activity::Activity & activity,
                                                            double window_s);
    [[nodiscard]] std::optional<double> peak_power_w(const activity::Activity & activity,
                                                     double window_s);
    [[nodiscard]] std::vector<PeakAverage> peak_averages(const activity::Activity & activity);
}
