#include <cmath>

#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/athlete.h"
#include "jolteon/metrics/load.h"

#include "metrics/samples.h"

using jolteon::metrics::Athlete;
using jolteon::metrics::Sex;
using jolteon::metrics::training_load;
using jolteon::test::activity_of;
using jolteon::test::pause_between;

namespace
{
    const Athlete athlete{.max_heart_rate_bpm = 200, .resting_heart_rate_bpm = 50};

    jolteon::activity::Activity steady_ten_minutes()
    {
        return activity_of({{.at_s = 0, .heart_rate_bpm = 125},
                            {.at_s = 300, .heart_rate_bpm = 125},
                            {.at_s = 600, .heart_rate_bpm = 125}});
    }
}

TEST(TrainingLoad, WeighsMinutesByHeartRateReserve)
{
    const double reserve = (125.0 - 50.0) / (200.0 - 50.0);
    const double expected = 10.0 * reserve * 0.64 * std::exp(1.92 * reserve);
    EXPECT_DOUBLE_EQ(training_load(steady_ten_minutes(), athlete).value_or(0.0), expected);
}

TEST(TrainingLoad, UsesTheFemaleCoefficients)
{
    Athlete female = athlete;
    female.sex = Sex::female;
    const double reserve = 0.5;
    const double expected = 10.0 * reserve * 0.86 * std::exp(1.67 * reserve);
    EXPECT_DOUBLE_EQ(training_load(steady_ten_minutes(), female).value_or(0.0), expected);
}

TEST(TrainingLoad, ClampsTheReserveAndSkipsPauses)
{
    const auto activity = activity_of({{.at_s = 0, .heart_rate_bpm = 40},
                                       {.at_s = 60, .heart_rate_bpm = 40},
                                       {.at_s = 120, .heart_rate_bpm = 210},
                                       {.at_s = 300, .heart_rate_bpm = 210}},
                                      {pause_between(120, 240)});
    const double minutes_at_full_reserve = 1.0 + 1.0;
    const double expected = minutes_at_full_reserve * 1.0 * 0.64 * std::exp(1.92);
    EXPECT_DOUBLE_EQ(training_load(activity, athlete).value_or(0.0), expected);
}

TEST(TrainingLoad, NeedsHeartRateAndBothAthleteValues)
{
    EXPECT_FALSE(training_load(activity_of({{.at_s = 0}, {.at_s = 60}}), athlete).has_value());
    EXPECT_FALSE(
        training_load(steady_ten_minutes(), Athlete{.max_heart_rate_bpm = 200}).has_value());
    EXPECT_FALSE(training_load(steady_ten_minutes(),
                               Athlete{.max_heart_rate_bpm = 50, .resting_heart_rate_bpm = 50})
                     .has_value());
}
