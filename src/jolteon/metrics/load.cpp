#include "jolteon/metrics/load.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/athlete.h"
#include "jolteon/metrics/intervals.h"

namespace jolteon::metrics
{
    namespace
    {
        struct Weighting
        {
            double factor{};
            double exponent{};
        };

        constexpr Weighting male_weighting{.factor = 0.64, .exponent = 1.92};
        constexpr Weighting female_weighting{.factor = 0.86, .exponent = 1.67};
        constexpr double seconds_per_minute{60.0};
    }

    std::optional<double> training_load(const activity::Activity & activity,
                                        const Athlete & athlete)
    {
        if(!athlete.max_heart_rate_bpm.has_value() || !athlete.resting_heart_rate_bpm.has_value() ||
           *athlete.max_heart_rate_bpm <= *athlete.resting_heart_rate_bpm)
        {
            return std::nullopt;
        }
        const double max_bpm = *athlete.max_heart_rate_bpm;
        const double rest_bpm = *athlete.resting_heart_rate_bpm;
        const Weighting weighting = athlete.sex == Sex::female ? female_weighting : male_weighting;
        std::optional<double> load{};
        for(const Interval & interval : active_intervals(activity))
        {
            const auto bpm = heart_rate_at(activity, interval.to);
            if(!bpm.has_value())
            {
                continue;
            }
            const double reserve = std::clamp((*bpm - rest_bpm) / (max_bpm - rest_bpm), 0.0, 1.0);
            const double minutes = interval.active_s / seconds_per_minute;
            load = load.value_or(0.0) +
                   (minutes * reserve * weighting.factor * std::exp(weighting.exponent * reserve));
        }
        return load;
    }
}
