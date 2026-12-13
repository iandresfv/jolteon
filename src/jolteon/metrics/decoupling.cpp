#include "jolteon/metrics/decoupling.h"

#include <algorithm>
#include <array>
#include <optional>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/intervals.h"

namespace jolteon::metrics
{
    namespace
    {
        struct Half
        {
            double distance_m{};
            double distance_s{};
            double heart_beats{};
            double heart_rate_s{};

            [[nodiscard]] std::optional<double> efficiency() const
            {
                if(distance_s <= 0.0 || heart_rate_s <= 0.0 || heart_beats <= 0.0)
                {
                    return std::nullopt;
                }
                return (distance_m / distance_s) / (heart_beats / heart_rate_s);
            }
        };

        void add_share(const activity::Activity & activity, const Interval & interval,
                       double share_s, Half & half)
        {
            if(share_s <= 0.0)
            {
                return;
            }
            const activity::Sample & from = activity.samples.at(interval.from);
            const activity::Sample & to = activity.samples.at(interval.to);
            if(from.distance_m.has_value() && to.distance_m.has_value())
            {
                half.distance_m +=
                    (*to.distance_m - *from.distance_m) * (share_s / interval.active_s);
                half.distance_s += share_s;
            }
            if(const auto bpm = heart_rate_at(activity, interval.to); bpm.has_value())
            {
                half.heart_beats += *bpm * share_s;
                half.heart_rate_s += share_s;
            }
        }
    }

    std::optional<double> aerobic_decoupling_percent(const activity::Activity & activity)
    {
        const auto intervals = active_intervals(activity);
        if(intervals.empty())
        {
            return std::nullopt;
        }
        const double middle_s = (intervals.back().start_s + intervals.back().active_s) / 2.0;
        std::array<Half, 2> halves{};
        for(const Interval & interval : intervals)
        {
            const double end_s = interval.start_s + interval.active_s;
            const double first_s = std::clamp(middle_s - interval.start_s, 0.0, interval.active_s);
            add_share(activity, interval, first_s, halves.at(0));
            add_share(activity, interval, (end_s - interval.start_s) - first_s, halves.at(1));
        }
        const auto first = halves.at(0).efficiency();
        const auto second = halves.at(1).efficiency();
        if(!first.has_value() || !second.has_value())
        {
            return std::nullopt;
        }
        return (*first - *second) / *first * 100.0;
    }
}
