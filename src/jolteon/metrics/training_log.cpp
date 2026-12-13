#include "jolteon/metrics/training_log.h"

#include <algorithm>
#include <chrono>
#include <optional>
#include <span>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/metrics/athlete.h"
#include "jolteon/metrics/load.h"
#include "jolteon/metrics/totals.h"

namespace jolteon::metrics
{
    namespace
    {
        constexpr std::chrono::days thursday_after_monday{3};
        constexpr std::chrono::days one_week{7};

        std::optional<double> plus(std::optional<double> total, std::optional<double> next)
        {
            if(!next.has_value())
            {
                return total;
            }
            return total.value_or(0.0) + *next;
        }

        double load_within(std::span<const LogEntry> entries, std::chrono::sys_days as_of,
                           std::chrono::days window)
        {
            double load{0.0};
            for(const LogEntry & entry : entries)
            {
                if(entry.day <= as_of && entry.day > as_of - window)
                {
                    load += entry.load.value_or(0.0);
                }
            }
            return load;
        }

        std::optional<LoadBalance> balance_of(std::span<const LogEntry> entries)
        {
            const bool any_load = std::ranges::any_of(entries, [](const LogEntry & entry)
                                                      { return entry.load.has_value(); });
            if(!any_load)
            {
                return std::nullopt;
            }
            const auto as_of = std::ranges::max(entries, {}, &LogEntry::day).day;
            LoadBalance balance{.as_of = as_of,
                                .acute_load = load_within(entries, as_of, acute_window),
                                .chronic_load = load_within(entries, as_of, chronic_window),
                                .ratio = std::nullopt};
            const auto weeks_in_chronic = static_cast<double>(chronic_window / acute_window);
            if(balance.chronic_load > 0.0)
            {
                balance.ratio = balance.acute_load / (balance.chronic_load / weeks_in_chronic);
            }
            return balance;
        }
    }

    std::chrono::sys_days monday_of(std::chrono::sys_days day)
    {
        const std::chrono::weekday weekday{day};
        return day - std::chrono::days{static_cast<int>(weekday.iso_encoding()) - 1};
    }

    IsoWeek iso_week(std::chrono::sys_days day)
    {
        const std::chrono::sys_days thursday = monday_of(day) + thursday_after_monday;
        const std::chrono::year year = std::chrono::year_month_day{thursday}.year();
        const std::chrono::sys_days first_day{year / std::chrono::January / 1};
        const auto weeks_before = (thursday - first_day) / one_week;
        return IsoWeek{.year = static_cast<int>(year),
                       .number = static_cast<unsigned>(weeks_before + 1)};
    }

    std::optional<LogEntry> log_entry(const activity::Activity & activity, const Athlete & athlete)
    {
        if(!activity.start_time.has_value())
        {
            return std::nullopt;
        }
        const auto local_start =
            *activity.start_time + activity.utc_offset.value_or(std::chrono::seconds{0});
        const Totals summed = totals(activity);
        return LogEntry{.day = std::chrono::floor<std::chrono::days>(local_start),
                        .distance_m = summed.distance_m,
                        .active_s = summed.active_s,
                        .load = training_load(activity, athlete)};
    }

    TrainingLog training_log(std::span<const LogEntry> entries)
    {
        TrainingLog log{};
        if(entries.empty())
        {
            return log;
        }
        const auto [first, last] = std::ranges::minmax(entries, {}, &LogEntry::day);
        for(auto monday = monday_of(first.day); monday <= last.day; monday += one_week)
        {
            WeekSummary week{.monday = monday, .week = iso_week(monday)};
            for(const LogEntry & entry : entries)
            {
                if(monday_of(entry.day) == monday)
                {
                    ++week.activities;
                    week.distance_m += entry.distance_m.value_or(0.0);
                    week.active_s += entry.active_s;
                    week.load = plus(week.load, entry.load);
                }
            }
            log.weeks.push_back(week);
        }
        log.balance = balance_of(entries);
        return log;
    }
}
