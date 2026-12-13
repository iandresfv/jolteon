#include "jolteon/metrics/intervals.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "jolteon/activity/activity.h"

namespace jolteon::metrics
{
    namespace
    {
        using Seconds = std::chrono::duration<double>;

        double paused_s(const activity::Activity & activity, std::chrono::sys_seconds from,
                        std::chrono::sys_seconds to)
        {
            double paused{0.0};
            for(const activity::Pause & pause : activity.pauses)
            {
                const auto overlap = std::min(to, pause.to) - std::max(from, pause.from);
                paused += std::max(Seconds{overlap}.count(), 0.0);
            }
            return paused;
        }
    }

    std::vector<Interval> active_intervals(const activity::Activity & activity)
    {
        std::vector<Interval> intervals{};
        double clock_s{0.0};
        for(std::size_t index{1}; index < activity.samples.size(); ++index)
        {
            const auto from = activity.samples.at(index - 1).time;
            const auto to = activity.samples.at(index).time;
            const double active_s = Seconds{to - from}.count() - paused_s(activity, from, to);
            if(active_s > 0.0)
            {
                intervals.push_back(Interval{
                    .from = index - 1, .to = index, .start_s = clock_s, .active_s = active_s});
                clock_s += active_s;
            }
        }
        return intervals;
    }

    std::vector<double> active_clock(const activity::Activity & activity)
    {
        std::vector<double> clock(activity.samples.size(), 0.0);
        for(const Interval & interval : active_intervals(activity))
        {
            clock.at(interval.to) = interval.start_s + interval.active_s;
        }
        for(std::size_t index{1}; index < clock.size(); ++index)
        {
            clock.at(index) = std::max(clock.at(index), clock.at(index - 1));
        }
        return clock;
    }

    std::optional<double> heart_rate_at(const activity::Activity & activity, std::size_t index)
    {
        return activity.samples.at(index).heart_rate_bpm.transform(
            [](std::uint8_t bpm) { return static_cast<double>(bpm); });
    }
}
