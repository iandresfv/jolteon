#include "jolteon/cli/info.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <format>
#include <functional>
#include <optional>
#include <ostream>
#include <print>
#include <ranges>
#include <string>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/cli/cells.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/named_value.h"
#include "jolteon/fit/value.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/profile/profile.h"
#include "jolteon/support/fit_time.h"
#include "jolteon/support/table.h"

namespace jolteon::cli
{
    namespace
    {
        using activity::Activity;
        using activity::Sample;

        support::Table key_value_table()
        {
            return support::Table{{{.heading = "", .align = support::Align::left},
                                   {.heading = "", .align = support::Align::left}}};
        }

        std::string device_text(const activity::Device & device, const InfoOptions & options)
        {
            std::vector<std::string> parts{};
            if(device.manufacturer.has_value())
            {
                const auto name = profile::enum_name("manufacturer", *device.manufacturer);
                parts.push_back(name.has_value()
                                    ? std::string{*name}
                                    : std::format("manufacturer {}", *device.manufacturer));
            }
            if(device.product_name.has_value())
            {
                parts.push_back(fit::escape_text(*device.product_name));
            }
            if(device.product.has_value())
            {
                parts.push_back(std::format("product {}", *device.product));
            }
            if(device.software_version.has_value())
            {
                parts.push_back(std::format("software {}", *device.software_version));
            }
            if(device.serial_number.has_value())
            {
                parts.push_back(std::format(
                    "serial {}", options.show_serial ? std::format("{}", *device.serial_number)
                                                     : std::string{hidden_text}));
            }
            if(parts.empty())
            {
                return std::string{missing_text};
            }
            return parts | std::views::join_with(std::string_view{", "}) |
                   std::ranges::to<std::string>();
        }

        std::string sport_text(const Activity & activity)
        {
            if(!activity.sport.has_value())
            {
                return std::string{missing_text};
            }
            if(!activity.sub_sport.has_value())
            {
                return enum_text("sport", activity.sport);
            }
            return std::format("{} / {}", enum_text("sport", activity.sport),
                               enum_text("sub_sport", activity.sub_sport));
        }

        template <typename T>
        std::size_t count_with(const std::vector<Sample> & samples,
                               std::optional<T> Sample::* member)
        {
            return static_cast<std::size_t>(std::ranges::count_if(
                samples, [member](const Sample & sample) { return (sample.*member).has_value(); }));
        }

        std::string samples_text(const Activity & activity)
        {
            const auto & samples = activity.samples;
            return std::format(
                "{} (heart rate {}, position {}, distance {}, speed {}, "
                "altitude {}, cadence {}, power {})",
                samples.size(), count_with(samples, &Sample::heart_rate_bpm),
                count_with(samples, &Sample::latitude_deg),
                count_with(samples, &Sample::distance_m), count_with(samples, &Sample::speed_mps),
                count_with(samples, &Sample::altitude_m), count_with(samples, &Sample::cadence_rpm),
                count_with(samples, &Sample::power_w));
        }

        std::string pauses_text(const Activity & activity)
        {
            const auto paused = std::ranges::fold_left(
                activity.pauses | std::views::transform([](const activity::Pause & pause)
                                                        { return pause.to - pause.from; }),
                std::chrono::seconds{0}, std::plus{});
            return std::format("{} ({} in total)", activity.pauses.size(),
                               support::format_duration(static_cast<double>(paused.count())));
        }

        void print_overview(const Activity & activity, const InfoOptions & options,
                            std::ostream & out)
        {
            auto table = key_value_table();
            table.add_row({"device", device_text(activity.device, options)});
            table.add_row({"sport", sport_text(activity)});
            table.add_row({"start", activity.start_time.has_value()
                                        ? support::format_time(*activity.start_time)
                                        : std::string{missing_text}});
            table.add_row({"samples", samples_text(activity)});
            table.add_row({"laps", std::format("{}", activity.laps.size())});
            table.add_row({"sessions", std::format("{}", activity.sessions.size())});
            table.add_row({"pauses", pauses_text(activity)});
            table.add_row(
                {"beat-to-beat", std::format("{} intervals", activity.rr_intervals_s.size())});
            std::print(out, "{}", table.render());
        }

        std::string with_unit(const std::string & value, std::string_view unit)
        {
            return value == missing_text ? value : std::format("{} {}", value, unit);
        }

        void print_watch_totals(const Activity & activity, std::ostream & out)
        {
            std::println(out, "\nwatch totals");
            if(activity.sessions.empty())
            {
                std::println(out, "  {}", missing_text);
                return;
            }
            const activity::Totals & totals = activity.sessions.front().totals;
            auto table = key_value_table();
            table.add_row({"  elapsed", duration(totals.elapsed_s)});
            table.add_row({"  timer", duration(totals.timer_s)});
            table.add_row({"  distance", kilometres(totals.distance_m)});
            table.add_row({"  avg pace", pace(totals.avg_speed_mps)});
            table.add_row({"  avg heart rate", with_unit(cell(totals.avg_heart_rate_bpm), "bpm")});
            table.add_row({"  max heart rate", with_unit(cell(totals.max_heart_rate_bpm), "bpm")});
            table.add_row({"  ascent", with_unit(cell(totals.ascent_m), "m")});
            table.add_row({"  descent", with_unit(cell(totals.descent_m), "m")});
            table.add_row({"  calories", with_unit(cell(totals.calories_kcal), "kcal")});
            std::print(out, "{}", table.render());
        }

        void print_message_counts(const Activity & activity, std::ostream & out)
        {
            std::println(out, "\nmessages");
            support::Table table{{{.heading = "", .align = support::Align::left},
                                  {.heading = "", .align = support::Align::right}}};
            for(const auto & [number, count] : activity.message_counts)
            {
                const auto name = profile::message_name(number);
                table.add_row({name.has_value() ? std::format("  {} ({})", *name, number)
                                                : std::format("  {}", number),
                               std::format("{}", count)});
            }
            std::print(out, "{}", table.render());
        }
    }

    void print_info(const Activity & activity, const InfoOptions & options, std::ostream & out)
    {
        print_overview(activity, options, out);
        print_watch_totals(activity, out);
        print_message_counts(activity, out);
    }

    int info(const std::filesystem::path & path, const InfoOptions & options, std::ostream & out,
             std::ostream & err)
    {
        const auto loaded = library::read_activity(path);
        if(!loaded.has_value())
        {
            std::println(err, "{}", loaded.error());
            return exit_failure;
        }
        print_info(*loaded, options, out);
        return exit_success;
    }
}
