#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "jolteon/activity/activity.h"

namespace jolteon::metrics
{
    struct ZoneTime
    {
        std::size_t zone{};
        std::uint8_t upper_bpm{};
        double active_s{};

        bool operator==(const ZoneTime &) const = default;
    };

    [[nodiscard]] std::vector<ZoneTime> time_in_zones(const activity::Activity & activity,
                                                      std::span<const std::uint8_t> upper_bpm);
}
