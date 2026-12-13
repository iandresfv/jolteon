#include "jolteon/cli/splits.h"

#include <cmath>
#include <filesystem>
#include <format>
#include <ostream>
#include <print>
#include <string>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/metrics/splits.h"
#include "jolteon/support/table.h"
#include "jolteon/support/units.h"

namespace jolteon::cli
{
    namespace
    {
        std::string climb(const metrics::Split & split)
        {
            if(!split.elevation_change_m.has_value())
            {
                return std::string{missing_text};
            }
            return std::format("{:+} m", std::lround(*split.elevation_change_m));
        }

        std::string split_pace(const metrics::Split & split)
        {
            if(!split.pace_s_per_km.has_value())
            {
                return std::string{missing_text};
            }
            return support::format_pace(*split.pace_s_per_km);
        }
    }

    void print_splits(const activity::Activity & activity, double every_m, std::ostream & out)
    {
        using support::Align;
        support::Table table{{{.heading = "split", .align = Align::right},
                              {.heading = "distance", .align = Align::right},
                              {.heading = "time", .align = Align::right},
                              {.heading = "pace", .align = Align::right},
                              {.heading = "avg hr", .align = Align::right},
                              {.heading = "climb", .align = Align::right}}};
        for(const metrics::Split & split : metrics::splits(activity, every_m))
        {
            table.add_row({std::format("{}", split.number), kilometres(split.distance_m),
                           duration(split.active_s), split_pace(split),
                           fixed(split.avg_heart_rate_bpm, 0), climb(split)});
        }
        std::print(out, "{}", table.render());
    }

    int splits(const std::filesystem::path & path, double every_m, std::ostream & out,
               std::ostream & err)
    {
        if(!(every_m > 0.0))
        {
            std::println(err,
                         "--every: the split length must be a positive number of metres, not {}",
                         every_m);
            return exit_usage;
        }
        const auto loaded = library::read_activity(path);
        if(!loaded.has_value())
        {
            std::println(err, "{}", loaded.error());
            return exit_failure;
        }
        print_splits(*loaded, every_m, out);
        return exit_success;
    }
}
