#include "jolteon/metrics/efforts.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/intervals.h"
#include "jolteon/metrics/window.h"

namespace jolteon::metrics
{
    namespace
    {
        std::vector<CurvePoint> distance_curve(const activity::Activity & activity)
        {
            const auto clock = active_clock(activity);
            std::vector<CurvePoint> curve{};
            for(std::size_t index{0}; index < activity.samples.size(); ++index)
            {
                const auto & distance_m = activity.samples.at(index).distance_m;
                if(!distance_m.has_value())
                {
                    continue;
                }
                const double along =
                    curve.empty() ? *distance_m : std::max(*distance_m, curve.back().along);
                curve.push_back(CurvePoint{.along = along, .value = clock.at(index)});
            }
            return curve;
        }

        template <typename Reading>
        std::vector<CurvePoint> integral_curve(const activity::Activity & activity, Reading reading)
        {
            const bool recorded =
                std::ranges::any_of(activity.samples, [&reading](const activity::Sample & sample)
                                    { return reading(sample).has_value(); });
            if(!recorded)
            {
                return {};
            }
            const auto clock = active_clock(activity);
            std::vector<double> integral(activity.samples.size(), 0.0);
            for(const Interval & interval : active_intervals(activity))
            {
                integral.at(interval.to) =
                    reading(activity.samples.at(interval.to)).value_or(0.0) * interval.active_s;
            }
            std::vector<CurvePoint> curve{};
            curve.reserve(activity.samples.size());
            double running{0.0};
            for(std::size_t index{0}; index < activity.samples.size(); ++index)
            {
                running += integral.at(index);
                curve.push_back(CurvePoint{.along = clock.at(index), .value = running});
            }
            return curve;
        }

        std::optional<double> heart_rate_of(const activity::Sample & sample)
        {
            return sample.heart_rate_bpm.transform([](std::uint8_t bpm)
                                                   { return static_cast<double>(bpm); });
        }

        std::optional<double> power_of(const activity::Sample & sample)
        {
            return sample.power_w.transform([](std::uint16_t watts)
                                            { return static_cast<double>(watts); });
        }

        std::optional<double> peak_mean(const std::vector<CurvePoint> & curve, double window_s)
        {
            return best_window(curve, window_s, std::greater{})
                .transform([window_s](double total) { return total / window_s; });
        }
    }

    std::optional<double> best_effort_s(const activity::Activity & activity, double distance_m)
    {
        return best_window(distance_curve(activity), distance_m, std::less{});
    }

    std::vector<BestEffort> best_efforts(const activity::Activity & activity)
    {
        const auto curve = distance_curve(activity);
        std::vector<BestEffort> efforts{};
        efforts.reserve(standard_distances.size());
        for(const Distance & distance : standard_distances)
        {
            efforts.push_back(
                BestEffort{.distance = distance,
                           .active_s = best_window(curve, distance.metres, std::less{})});
        }
        return efforts;
    }

    std::optional<double> peak_heart_rate_bpm(const activity::Activity & activity, double window_s)
    {
        return peak_mean(integral_curve(activity, heart_rate_of), window_s);
    }

    std::optional<double> peak_power_w(const activity::Activity & activity, double window_s)
    {
        return peak_mean(integral_curve(activity, power_of), window_s);
    }

    std::vector<PeakAverage> peak_averages(const activity::Activity & activity)
    {
        const auto heart_rate = integral_curve(activity, heart_rate_of);
        const auto power = integral_curve(activity, power_of);
        std::vector<PeakAverage> peaks{};
        peaks.reserve(peak_windows_s.size());
        for(const double window_s : peak_windows_s)
        {
            peaks.push_back(PeakAverage{.window_s = window_s,
                                        .heart_rate_bpm = peak_mean(heart_rate, window_s),
                                        .power_w = peak_mean(power, window_s)});
        }
        return peaks;
    }
}
