#include "jolteon/cli/best.h"

#include <filesystem>
#include <format>
#include <optional>
#include <ostream>
#include <print>
#include <string>
#include <string_view>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/metrics/efforts.h"
#include "jolteon/support/table.h"
#include "jolteon/support/units.h"

namespace jolteon::cli
{
    namespace
    {
        constexpr double seconds_per_minute{60.0};

        std::string with_unit(std::string value, std::string_view unit)
        {
            return value == missing_text ? value : std::format("{} {}", value, unit);
        }

        std::string effort_pace(const metrics::BestEffort & effort)
        {
            if(!effort.active_s.has_value() || *effort.active_s <= 0.0)
            {
                return std::string{missing_text};
            }
            return support::format_pace(*effort.active_s /
                                        (effort.distance.metres / support::metres_per_kilometre));
        }
    }

    void print_best(const activity::Activity & activity, std::ostream & out)
    {
        using support::Align;
        support::Table efforts{{{.heading = "best effort", .align = Align::left},
                                {.heading = "time", .align = Align::right},
                                {.heading = "pace", .align = Align::right}}};
        for(const metrics::BestEffort & effort : metrics::best_efforts(activity))
        {
            efforts.add_row({std::string{effort.distance.name}, duration(effort.active_s),
                             effort_pace(effort)});
        }
        std::print(out, "{}", efforts.render());

        support::Table peaks{{{.heading = "peak average", .align = Align::left},
                              {.heading = "heart rate", .align = Align::right},
                              {.heading = "power", .align = Align::right}}};
        for(const metrics::PeakAverage & peak : metrics::peak_averages(activity))
        {
            peaks.add_row({std::format("{:.0f} min", peak.window_s / seconds_per_minute),
                           with_unit(fixed(peak.heart_rate_bpm, 0), "bpm"),
                           with_unit(fixed(peak.power_w, 0), "W")});
        }
        std::print(out, "\n{}", peaks.render());
    }

    int best(const std::filesystem::path & path, std::ostream & out, std::ostream & err)
    {
        const auto loaded = library::read_activity(path);
        if(!loaded.has_value())
        {
            std::println(err, "{}", loaded.error());
            return exit_failure;
        }
        print_best(*loaded, out);
        return exit_success;
    }
}
