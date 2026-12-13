#include "jolteon/metrics/zones.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/intervals.h"

namespace jolteon::metrics
{
    std::vector<ZoneTime> time_in_zones(const activity::Activity & activity,
                                        std::span<const std::uint8_t> upper_bpm)
    {
        std::vector<ZoneTime> zones{};
        for(std::size_t index{0}; index < upper_bpm.size(); ++index)
        {
            zones.push_back(
                ZoneTime{.zone = index + 1, .upper_bpm = upper_bpm[index], .active_s = 0.0});
        }
        if(zones.empty())
        {
            return zones;
        }
        for(const Interval & interval : active_intervals(activity))
        {
            const auto bpm = activity.samples.at(interval.to).heart_rate_bpm;
            if(!bpm.has_value())
            {
                continue;
            }
            const auto found = std::ranges::find_if(zones, [bpm](const ZoneTime & zone)
                                                    { return *bpm <= zone.upper_bpm; });
            (found == zones.end() ? zones.back() : *found).active_s += interval.active_s;
        }
        return zones;
    }
}
