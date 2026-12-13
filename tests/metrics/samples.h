#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/support/fit_time.h"

namespace jolteon::test
{
    inline constexpr std::uint32_t metrics_start{1100000000};

    struct Point
    {
        std::uint32_t at_s{};
        std::optional<double> distance_m{};
        std::optional<std::uint8_t> heart_rate_bpm{};
        std::optional<double> altitude_m{};
    };

    inline std::chrono::sys_seconds time_at(std::uint32_t offset_s)
    {
        return support::from_fit_time(metrics_start + offset_s);
    }

    inline activity::Activity activity_of(const std::vector<Point> & points,
                                          const std::vector<activity::Pause> & pauses = {})
    {
        activity::Activity built{};
        for(const Point & point : points)
        {
            built.samples.push_back(activity::Sample{.time = time_at(point.at_s),
                                                     .altitude_m = point.altitude_m,
                                                     .distance_m = point.distance_m,
                                                     .heart_rate_bpm = point.heart_rate_bpm});
        }
        built.pauses = pauses;
        return built;
    }

    inline activity::Pause pause_between(std::uint32_t from_s, std::uint32_t to_s)
    {
        return activity::Pause{.from = time_at(from_s), .to = time_at(to_s)};
    }
}
