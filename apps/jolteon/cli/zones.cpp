#include "jolteon/cli/zones.h"

#include <cstdint>
#include <filesystem>
#include <format>
#include <optional>
#include <ostream>
#include <print>
#include <span>
#include <string>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/athlete.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/metrics/athlete.h"
#include "jolteon/metrics/zones.h"
#include "jolteon/support/table.h"

namespace jolteon::cli
{
    namespace
    {
        constexpr double percent{100.0};
    }

    void print_zones(const activity::Activity & activity, std::span<const std::uint8_t> upper_bpm,
                     std::ostream & out)
    {
        const auto zones = metrics::time_in_zones(activity, upper_bpm);
        double total_s{0.0};
        for(const metrics::ZoneTime & zone : zones)
        {
            total_s += zone.active_s;
        }
        using support::Align;
        support::Table table{{{.heading = "zone", .align = Align::right},
                              {.heading = "up to", .align = Align::right},
                              {.heading = "time", .align = Align::right},
                              {.heading = "share", .align = Align::right}}};
        for(const metrics::ZoneTime & zone : zones)
        {
            const auto share = total_s > 0.0
                                   ? std::optional<double>{zone.active_s / total_s * percent}
                                   : std::nullopt;
            table.add_row(
                {std::format("{}", zone.zone), std::format("{} bpm", zone.upper_bpm),
                 duration(zone.active_s),
                 share.has_value() ? std::format("{:.0f} %", *share) : std::string{missing_text}});
        }
        std::print(out, "{}", table.render());
    }

    int zones(const std::filesystem::path & path, const AthleteOptions & options,
              std::ostream & out, std::ostream & err)
    {
        const auto athlete = resolve_athlete(options);
        if(!athlete.has_value())
        {
            std::println(err, "{}", athlete.error());
            return exit_usage;
        }
        const auto bounds = metrics::zone_bounds(*athlete);
        if(bounds.empty())
        {
            std::println(
                err, "zones need a maximum heart rate: pass --max-hr, or set max_hr or zones in {}",
                options.file.value_or(std::string{default_athlete_file}));
            return exit_usage;
        }
        const auto loaded = library::read_activity(path);
        if(!loaded.has_value())
        {
            std::println(err, "{}", loaded.error());
            return exit_failure;
        }
        print_zones(*loaded, bounds, out);
        return exit_success;
    }
}
