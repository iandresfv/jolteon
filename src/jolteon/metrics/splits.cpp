#include "jolteon/metrics/splits.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/intervals.h"
#include "jolteon/support/units.h"

namespace jolteon::metrics
{
    namespace
    {
        struct TrackPoint
        {
            double active_s{};
            double distance_m{};
            std::optional<double> altitude_m{};
        };

        struct Boundary
        {
            double active_s{};
            double distance_m{};
            std::optional<double> altitude_m{};
        };

        std::vector<TrackPoint> track_of(const activity::Activity & activity)
        {
            const auto clock = active_clock(activity);
            std::vector<TrackPoint> track{};
            for(std::size_t index{0}; index < activity.samples.size(); ++index)
            {
                const activity::Sample & sample = activity.samples.at(index);
                if(!sample.distance_m.has_value())
                {
                    continue;
                }
                const double distance_m =
                    track.empty() ? *sample.distance_m
                                  : std::max(*sample.distance_m, track.back().distance_m);
                track.push_back(TrackPoint{.active_s = clock.at(index),
                                           .distance_m = distance_m,
                                           .altitude_m = sample.altitude_m});
            }
            return track;
        }

        double between(double from, double to, double fraction)
        {
            return from + ((to - from) * fraction);
        }

        Boundary boundary_at(const TrackPoint & before, const TrackPoint & after, double distance_m)
        {
            const double fraction =
                (distance_m - before.distance_m) / (after.distance_m - before.distance_m);
            std::optional<double> altitude_m{};
            if(before.altitude_m.has_value() && after.altitude_m.has_value())
            {
                altitude_m = between(*before.altitude_m, *after.altitude_m, fraction);
            }
            return Boundary{.active_s = between(before.active_s, after.active_s, fraction),
                            .distance_m = distance_m,
                            .altitude_m = altitude_m};
        }

        Boundary boundary_of(const TrackPoint & point)
        {
            return Boundary{.active_s = point.active_s,
                            .distance_m = point.distance_m,
                            .altitude_m = point.altitude_m};
        }

        std::optional<double> heart_rate_between(const activity::Activity & activity,
                                                 const std::vector<Interval> & intervals,
                                                 double from_s, double to_s)
        {
            double weighted{0.0};
            double weight_s{0.0};
            for(const Interval & interval : intervals)
            {
                const double overlap_s = std::min(to_s, interval.start_s + interval.active_s) -
                                         std::max(from_s, interval.start_s);
                const auto bpm = heart_rate_at(activity, interval.to);
                if(overlap_s > 0.0 && bpm.has_value())
                {
                    weighted += *bpm * overlap_s;
                    weight_s += overlap_s;
                }
            }
            if(weight_s <= 0.0)
            {
                return std::nullopt;
            }
            return weighted / weight_s;
        }

        Split split_between(const activity::Activity & activity,
                            const std::vector<Interval> & intervals, std::size_t number,
                            const Boundary & start, const Boundary & end)
        {
            Split split{.number = number,
                        .distance_m = end.distance_m - start.distance_m,
                        .active_s = end.active_s - start.active_s};
            if(split.active_s > 0.0)
            {
                split.pace_s_per_km = support::pace_s_per_km(split.distance_m / split.active_s);
            }
            split.avg_heart_rate_bpm =
                heart_rate_between(activity, intervals, start.active_s, end.active_s);
            if(start.altitude_m.has_value() && end.altitude_m.has_value())
            {
                split.elevation_change_m = *end.altitude_m - *start.altitude_m;
            }
            return split;
        }
    }

    std::vector<Split> splits(const activity::Activity & activity, double every_m)
    {
        const auto track = track_of(activity);
        if(track.size() < 2 || !(every_m > 0.0))
        {
            return {};
        }
        const auto intervals = active_intervals(activity);
        std::vector<Split> result{};
        Boundary start = boundary_of(track.front());
        double next_m = track.front().distance_m + every_m;
        for(std::size_t index{1}; index < track.size(); ++index)
        {
            while(track.at(index).distance_m >= next_m && next_m < track.back().distance_m)
            {
                const Boundary end = boundary_at(track.at(index - 1), track.at(index), next_m);
                result.push_back(split_between(activity, intervals, result.size() + 1, start, end));
                start = end;
                next_m += every_m;
            }
        }
        const Boundary end = boundary_of(track.back());
        if(end.distance_m > start.distance_m)
        {
            result.push_back(split_between(activity, intervals, result.size() + 1, start, end));
        }
        return result;
    }

    std::optional<double> elevation_gain(const activity::Activity & activity, double threshold_m)
    {
        std::optional<double> low{};
        std::optional<double> high{};
        double gain_m{0.0};
        for(const activity::Sample & sample : activity.samples)
        {
            if(!sample.altitude_m.has_value())
            {
                continue;
            }
            const double altitude_m = *sample.altitude_m;
            if(!low.has_value() || (!high.has_value() && altitude_m < *low))
            {
                low = altitude_m;
            }
            else if(high.has_value())
            {
                if(altitude_m > *high)
                {
                    high = altitude_m;
                }
                else if(*high - altitude_m >= threshold_m)
                {
                    gain_m += *high - *low;
                    low = altitude_m;
                    high.reset();
                }
            }
            else if(altitude_m - *low >= threshold_m)
            {
                high = altitude_m;
            }
        }
        if(!low.has_value())
        {
            return std::nullopt;
        }
        if(high.has_value())
        {
            gain_m += *high - *low;
        }
        return gain_m;
    }
}
