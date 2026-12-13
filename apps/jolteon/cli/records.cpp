#include "jolteon/cli/records.h"

#include <filesystem>
#include <format>
#include <optional>
#include <ostream>
#include <print>
#include <string>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/support/fit_time.h"
#include "jolteon/support/table.h"

namespace jolteon::cli
{
    namespace
    {
        constexpr int metre_decimals{1};
        constexpr int speed_decimals{2};
        constexpr int degree_decimals{6};

        template <typename T> std::string csv_cell(const std::optional<T> & value)
        {
            return value.has_value() ? std::format("{}", *value) : std::string{};
        }

        double elapsed_s(const activity::Activity & activity, const activity::Sample & sample)
        {
            return static_cast<double>((sample.time - activity.samples.front().time).count());
        }

        void print_csv(const activity::Activity & activity, std::ostream & out)
        {
            std::println(
                out, "time,elapsed_s,latitude_deg,longitude_deg,altitude_m,distance_m,speed_mps,"
                     "heart_rate_bpm,cadence_rpm,power_w,temperature_c");
            for(const activity::Sample & sample : activity.samples)
            {
                std::println(out, "{},{},{},{},{},{},{},{},{},{},{}",
                             support::format_time(sample.time), elapsed_s(activity, sample),
                             csv_cell(sample.latitude_deg), csv_cell(sample.longitude_deg),
                             csv_cell(sample.altitude_m), csv_cell(sample.distance_m),
                             csv_cell(sample.speed_mps), csv_cell(sample.heart_rate_bpm),
                             csv_cell(sample.cadence_rpm), csv_cell(sample.power_w),
                             csv_cell(sample.temperature_c));
            }
        }

        void print_table(const activity::Activity & activity, std::ostream & out)
        {
            using support::Align;
            support::Table table{{{.heading = "time", .align = Align::right},
                                  {.heading = "distance m", .align = Align::right},
                                  {.heading = "speed m/s", .align = Align::right},
                                  {.heading = "pace", .align = Align::right},
                                  {.heading = "hr", .align = Align::right},
                                  {.heading = "cadence", .align = Align::right},
                                  {.heading = "altitude m", .align = Align::right},
                                  {.heading = "power", .align = Align::right},
                                  {.heading = "latitude", .align = Align::right},
                                  {.heading = "longitude", .align = Align::right}}};
            for(const activity::Sample & sample : activity.samples)
            {
                table.add_row({support::format_duration(elapsed_s(activity, sample)),
                               fixed(sample.distance_m, metre_decimals),
                               fixed(sample.speed_mps, speed_decimals), pace(sample.speed_mps),
                               cell(sample.heart_rate_bpm), fixed(sample.cadence_rpm, 0),
                               fixed(sample.altitude_m, metre_decimals), cell(sample.power_w),
                               fixed(sample.latitude_deg, degree_decimals),
                               fixed(sample.longitude_deg, degree_decimals)});
            }
            std::print(out, "{}", table.render());
        }
    }

    void print_records(const activity::Activity & activity, RecordFormat format, std::ostream & out)
    {
        if(format == RecordFormat::csv)
        {
            print_csv(activity, out);
            return;
        }
        print_table(activity, out);
    }

    int records(const std::filesystem::path & path, RecordFormat format, std::ostream & out,
                std::ostream & err)
    {
        const auto loaded = library::read_activity(path);
        if(!loaded.has_value())
        {
            std::println(err, "{}", loaded.error());
            return exit_failure;
        }
        print_records(*loaded, format, out);
        return exit_success;
    }
}
