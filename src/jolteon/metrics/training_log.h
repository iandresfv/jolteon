#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/athlete.h"

namespace jolteon::metrics
{
    struct IsoWeek
    {
        int year{};
        unsigned number{};

        auto operator<=>(const IsoWeek &) const = default;
    };

    [[nodiscard]] IsoWeek iso_week(std::chrono::sys_days day);
    [[nodiscard]] std::chrono::sys_days monday_of(std::chrono::sys_days day);

    struct LogEntry
    {
        std::chrono::sys_days day{};
        std::optional<double> distance_m{};
        double active_s{};
        std::optional<double> load{};

        bool operator==(const LogEntry &) const = default;
    };

    [[nodiscard]] std::optional<LogEntry> log_entry(const activity::Activity & activity,
                                                    const Athlete & athlete);

    struct WeekSummary
    {
        std::chrono::sys_days monday{};
        IsoWeek week{};
        std::size_t activities{};
        double distance_m{};
        double active_s{};
        std::optional<double> load{};

        bool operator==(const WeekSummary &) const = default;
    };

    struct LoadBalance
    {
        std::chrono::sys_days as_of{};
        double acute_load{};
        double chronic_load{};
        std::optional<double> ratio{};

        bool operator==(const LoadBalance &) const = default;
    };

    inline constexpr std::chrono::days acute_window{7};
    inline constexpr std::chrono::days chronic_window{28};

    struct TrainingLog
    {
        std::vector<WeekSummary> weeks{};
        std::optional<LoadBalance> balance{};
    };

    [[nodiscard]] TrainingLog training_log(std::span<const LogEntry> entries);
}
