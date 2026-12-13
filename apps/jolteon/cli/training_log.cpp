#include "jolteon/cli/training_log.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <format>
#include <optional>
#include <ostream>
#include <print>
#include <string>
#include <vector>

#include "jolteon/cli/athlete.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/library/find_activities.h"
#include "jolteon/library/read_file.h"
#include "jolteon/metrics/training_log.h"
#include "jolteon/support/table.h"

namespace jolteon::cli
{
    namespace
    {
        std::string week_text(const metrics::IsoWeek & week)
        {
            return std::format("{}-W{:02}", week.year, week.number);
        }

        void print_balance(const metrics::LoadBalance & balance, std::ostream & out)
        {
            support::Table table{{{.heading = "", .align = support::Align::left},
                                  {.heading = "", .align = support::Align::right}}};
            table.add_row({"7-day load", fixed(balance.acute_load, 0)});
            table.add_row({"28-day load", fixed(balance.chronic_load, 0)});
            table.add_row({"ratio", fixed(balance.ratio, 2)});
            std::println(out, "\nas of {:%F}", balance.as_of);
            std::print(out, "{}", table.render());
        }
    }

    void print_training_log(const metrics::TrainingLog & log, std::size_t weeks, std::ostream & out)
    {
        using support::Align;
        support::Table table{{{.heading = "week", .align = Align::left},
                              {.heading = "starts", .align = Align::left},
                              {.heading = "activities", .align = Align::right},
                              {.heading = "distance", .align = Align::right},
                              {.heading = "time", .align = Align::right},
                              {.heading = "load", .align = Align::right}}};
        const std::size_t skipped = log.weeks.size() - std::min(weeks, log.weeks.size());
        for(std::size_t index{skipped}; index < log.weeks.size(); ++index)
        {
            const metrics::WeekSummary & week = log.weeks.at(index);
            table.add_row({week_text(week.week), std::format("{:%F}", week.monday),
                           std::format("{}", week.activities), kilometres(week.distance_m),
                           duration(week.active_s), fixed(week.load, 0)});
        }
        std::print(out, "{}", table.render());
        if(log.balance.has_value())
        {
            print_balance(*log.balance, out);
        }
    }

    int training_log(const std::filesystem::path & directory, const LogOptions & options,
                     std::ostream & out, std::ostream & err)
    {
        if(options.weeks == 0)
        {
            std::println(err, "--weeks: the number of weeks must be at least 1");
            return exit_usage;
        }
        const auto athlete = resolve_athlete(options.athlete);
        if(!athlete.has_value())
        {
            std::println(err, "{}", athlete.error());
            return exit_usage;
        }
        const auto discovery = library::find_activities(directory);
        if(!discovery.has_value())
        {
            std::println(err, "{}", library::describe(discovery.error()));
            return exit_failure;
        }
        for(const library::SkippedFile & skipped : discovery->skipped)
        {
            std::println(err, "skipped {}", skipped.message);
        }
        std::vector<metrics::LogEntry> entries{};
        for(const library::FoundActivity & found : discovery->activities)
        {
            if(const auto entry = metrics::log_entry(found.activity, *athlete); entry.has_value())
            {
                entries.push_back(*entry);
            }
        }
        print_training_log(metrics::training_log(entries), options.weeks, out);
        return exit_success;
    }
}
