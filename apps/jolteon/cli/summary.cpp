#include "jolteon/cli/summary.h"

#include <filesystem>
#include <format>
#include <optional>
#include <ostream>
#include <print>
#include <string>
#include <string_view>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/athlete.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/metrics/athlete.h"
#include "jolteon/metrics/decoupling.h"
#include "jolteon/metrics/load.h"
#include "jolteon/metrics/splits.h"
#include "jolteon/metrics/totals.h"
#include "jolteon/support/table.h"

namespace jolteon::cli
{
    namespace
    {
        std::string with_unit(std::string value, std::string_view unit)
        {
            return value == missing_text ? value : std::format("{} {}", value, unit);
        }

        template <typename T> std::optional<double> as_double(const std::optional<T> & value)
        {
            return value.transform([](T number) { return static_cast<double>(number); });
        }
    }

    void print_summary(const activity::Activity & activity, const metrics::Athlete & athlete,
                       std::ostream & out)
    {
        const metrics::Totals computed = metrics::totals(activity);
        const activity::Totals watch =
            activity.sessions.empty() ? activity::Totals{} : activity.sessions.front().totals;

        using support::Align;
        support::Table table{{{.heading = "", .align = Align::left},
                              {.heading = "computed", .align = Align::right},
                              {.heading = "watch", .align = Align::right}}};
        table.add_row({"distance", kilometres(computed.distance_m), kilometres(watch.distance_m)});
        table.add_row({"time", duration(computed.active_s), duration(watch.timer_s)});
        table.add_row({"elapsed", duration(computed.elapsed_s), duration(watch.elapsed_s)});
        table.add_row({"pace", pace(computed.avg_speed_mps), pace(watch.avg_speed_mps)});
        table.add_row({"avg heart rate", with_unit(fixed(computed.avg_heart_rate_bpm, 0), "bpm"),
                       with_unit(cell(watch.avg_heart_rate_bpm), "bpm")});
        table.add_row({"max heart rate",
                       with_unit(cell(as_double(computed.max_heart_rate_bpm)), "bpm"),
                       with_unit(cell(watch.max_heart_rate_bpm), "bpm")});
        table.add_row({"ascent", with_unit(fixed(metrics::elevation_gain(activity), 0), "m"),
                       with_unit(cell(watch.ascent_m), "m")});
        std::print(out, "{}", table.render());

        support::Table extra{
            {{.heading = "", .align = Align::left}, {.heading = "", .align = Align::left}}};
        extra.add_row({"decoupling",
                       with_unit(fixed(metrics::aerobic_decoupling_percent(activity), 1), "%")});
        extra.add_row({"load", fixed(metrics::training_load(activity, athlete), 0)});
        std::print(out, "\n{}", extra.render());
    }

    int summary(const std::filesystem::path & path, const AthleteOptions & options,
                std::ostream & out, std::ostream & err)
    {
        const auto athlete = resolve_athlete(options);
        if(!athlete.has_value())
        {
            std::println(err, "{}", athlete.error());
            return exit_usage;
        }
        const auto loaded = library::read_activity(path);
        if(!loaded.has_value())
        {
            std::println(err, "{}", loaded.error());
            return exit_failure;
        }
        print_summary(*loaded, *athlete, out);
        return exit_success;
    }
}
