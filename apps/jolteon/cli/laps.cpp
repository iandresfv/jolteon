#include "jolteon/cli/laps.h"

#include <cstddef>
#include <filesystem>
#include <format>
#include <optional>
#include <ostream>
#include <print>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/support/table.h"

namespace jolteon::cli
{
    namespace
    {
        std::optional<double> offset_s(const activity::Activity & activity,
                                       const activity::Lap & lap)
        {
            if(!activity.start_time.has_value() || !lap.totals.start_time.has_value())
            {
                return std::nullopt;
            }
            return static_cast<double>((*lap.totals.start_time - *activity.start_time).count());
        }
    }

    void print_laps(const activity::Activity & activity, std::ostream & out)
    {
        using support::Align;
        support::Table table{{{.heading = "lap", .align = Align::right},
                              {.heading = "start", .align = Align::right},
                              {.heading = "time", .align = Align::right},
                              {.heading = "elapsed", .align = Align::right},
                              {.heading = "distance", .align = Align::right},
                              {.heading = "pace", .align = Align::right},
                              {.heading = "avg hr", .align = Align::right},
                              {.heading = "max hr", .align = Align::right},
                              {.heading = "cadence", .align = Align::right},
                              {.heading = "ascent", .align = Align::right},
                              {.heading = "intensity", .align = Align::left},
                              {.heading = "trigger", .align = Align::left}}};
        for(std::size_t index{0}; index < activity.laps.size(); ++index)
        {
            const activity::Lap & lap = activity.laps.at(index);
            const activity::Totals & totals = lap.totals;
            table.add_row({std::format("{}", index + 1), duration(offset_s(activity, lap)),
                           duration(totals.timer_s), duration(totals.elapsed_s),
                           kilometres(totals.distance_m), pace(totals.avg_speed_mps),
                           cell(totals.avg_heart_rate_bpm), cell(totals.max_heart_rate_bpm),
                           cell(totals.avg_cadence_rpm), cell(totals.ascent_m),
                           enum_text("intensity", lap.intensity),
                           enum_text("lap_trigger", lap.trigger)});
        }
        std::print(out, "{}", table.render());
    }

    int laps(const std::filesystem::path & path, std::ostream & out, std::ostream & err)
    {
        const auto loaded = library::read_activity(path);
        if(!loaded.has_value())
        {
            std::println(err, "{}", loaded.error());
            return exit_failure;
        }
        print_laps(*loaded, out);
        return exit_success;
    }
}
