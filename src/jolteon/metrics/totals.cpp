#include "jolteon/metrics/totals.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/intervals.h"
#include "jolteon/support/units.h"

namespace jolteon::metrics
{
    namespace
    {
        std::optional<double> distance_of(const activity::Activity & activity)
        {
            std::vector<double> distances{};
            for(const activity::Sample & sample : activity.samples)
            {
                if(sample.distance_m.has_value())
                {
                    distances.push_back(*sample.distance_m);
                }
            }
            if(distances.empty())
            {
                return std::nullopt;
            }
            return distances.back() - distances.front();
        }

        std::optional<double> mean_heart_rate(const activity::Activity & activity,
                                              const std::vector<Interval> & intervals)
        {
            double weighted{0.0};
            double weight_s{0.0};
            for(const Interval & interval : intervals)
            {
                if(const auto bpm = heart_rate_at(activity, interval.to); bpm.has_value())
                {
                    weighted += *bpm * interval.active_s;
                    weight_s += interval.active_s;
                }
            }
            if(weight_s <= 0.0)
            {
                return std::nullopt;
            }
            return weighted / weight_s;
        }

        std::optional<std::uint8_t> max_heart_rate(const activity::Activity & activity)
        {
            std::optional<std::uint8_t> highest{};
            for(const activity::Sample & sample : activity.samples)
            {
                if(sample.heart_rate_bpm.has_value())
                {
                    highest = std::max(highest.value_or(0), *sample.heart_rate_bpm);
                }
            }
            return highest;
        }
    }

    Totals totals(const activity::Activity & activity)
    {
        Totals result{};
        if(activity.samples.empty())
        {
            return result;
        }
        const auto intervals = active_intervals(activity);
        result.distance_m = distance_of(activity);
        result.elapsed_s = std::chrono::duration<double>{activity.samples.back().time -
                                                         activity.samples.front().time}
                               .count();
        for(const Interval & interval : intervals)
        {
            result.active_s += interval.active_s;
        }
        if(result.distance_m.has_value() && result.active_s > 0.0)
        {
            result.avg_speed_mps = *result.distance_m / result.active_s;
            result.pace_s_per_km = support::pace_s_per_km(*result.avg_speed_mps);
        }
        result.avg_heart_rate_bpm = mean_heart_rate(activity, intervals);
        result.max_heart_rate_bpm = max_heart_rate(activity);
        return result;
    }
}
