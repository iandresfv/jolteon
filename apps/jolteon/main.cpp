#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <print>
#include <string>
#include <thread>
#include <vector>

#include <CLI/CLI.hpp>

#include "jolteon/cli/athlete.h"
#include "jolteon/cli/best.h"
#include "jolteon/cli/check.h"
#include "jolteon/cli/dump.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/info.h"
#include "jolteon/cli/laps.h"
#include "jolteon/cli/records.h"
#include "jolteon/cli/splits.h"
#include "jolteon/cli/summary.h"
#include "jolteon/cli/sync.h"
#include "jolteon/cli/training_log.h"
#include "jolteon/cli/zones.h"
#include "jolteon/garmin/curl_http_client.h"
#include "jolteon/metrics/splits.h"
#include "jolteon/support/version.h"

namespace
{
    constexpr int highest_heart_rate_bpm{std::numeric_limits<std::uint8_t>::max()};

    void add_athlete_options(CLI::App & command, jolteon::cli::AthleteOptions & options)
    {
        command
            .add_option("--max-hr", options.max_heart_rate_bpm,
                        "Maximum heart rate, in beats per minute")
            ->check(CLI::Range(1, highest_heart_rate_bpm));
        command
            .add_option("--rest-hr", options.resting_heart_rate_bpm,
                        "Resting heart rate, in beats per minute")
            ->check(CLI::Range(1, highest_heart_rate_bpm));
        command.add_option("--sex", options.sex, "male or female, for the load formula")
            ->check(CLI::IsMember({"male", "female"}));
        command.add_option(
            "--athlete", options.file,
            "File of key = value lines: max_hr, rest_hr, sex, zones (default data/athlete.conf)");
    }

    int run(int argc, char ** argv)
    {
        CLI::App app{"Reads the activity files a sports watch writes.", "jolteon"};
        app.set_version_flag("--version", jolteon::support::version_line());
        app.require_subcommand(0, 1);

        std::vector<std::filesystem::path> check_paths{};
        auto * check = app.add_subcommand(
            "check", "Report whether each FIT file decodes, or the error and its byte offset");
        check->add_option("files", check_paths, "FIT files")->required();

        std::filesystem::path dump_path{};
        jolteon::cli::DumpOptions dump_options{};
        auto * dump = app.add_subcommand("dump", "Print every message and field of a FIT file");
        dump->add_option("file", dump_path, "FIT file")->required();
        dump->add_option("--message", dump_options.message,
                         "Only messages with this global number");
        dump->add_option("--limit", dump_options.limit, "Print at most this many messages");
        dump->add_flag("--canonical", dump_options.canonical,
                       "One stable line per message, keyed by numbers");
        dump->add_flag("--raw", dump_options.raw,
                       "Numbers and raw values instead of names and units");
        dump->add_flag("--show-serial", dump_options.show_serial, "Print device serial numbers");

        std::filesystem::path info_path{};
        jolteon::cli::InfoOptions info_options{};
        auto * info = app.add_subcommand(
            "info", "Print the device, sport, start, the watch's totals and message counts");
        info->add_option("file", info_path, "FIT activity file")->required();
        info->add_flag("--show-serial", info_options.show_serial, "Print the device serial number");

        std::filesystem::path laps_path{};
        auto * laps = app.add_subcommand("laps", "Print one row per lap, as the watch recorded it");
        laps->add_option("file", laps_path, "FIT activity file")->required();

        std::filesystem::path records_path{};
        std::string records_format{"table"};
        auto * records = app.add_subcommand("records", "Print one row per sample");
        records->add_option("file", records_path, "FIT activity file")->required();
        records->add_option("--format", records_format, "table or csv")
            ->check(CLI::IsMember({"table", "csv"}));

        std::filesystem::path summary_path{};
        jolteon::cli::AthleteOptions summary_athlete{};
        auto * summary = app.add_subcommand(
            "summary",
            "Print computed totals next to the watch's, with decoupling and training load");
        summary->add_option("file", summary_path, "FIT activity file")->required();
        add_athlete_options(*summary, summary_athlete);

        std::filesystem::path splits_path{};
        double splits_every_m{jolteon::metrics::default_split_m};
        auto * splits = app.add_subcommand("splits", "Print one row per split of equal distance");
        splits->add_option("file", splits_path, "FIT activity file")->required();
        splits->add_option("--every", splits_every_m, "Split length in metres (default 1000)");

        std::filesystem::path best_path{};
        auto * best =
            app.add_subcommand("best", "Print the fastest efforts and the highest averages");
        best->add_option("file", best_path, "FIT activity file")->required();

        std::filesystem::path zones_path{};
        jolteon::cli::AthleteOptions zones_athlete{};
        auto * zones =
            app.add_subcommand("zones", "Print the active time spent in each heart rate zone");
        zones->add_option("file", zones_path, "FIT activity file")->required();
        add_athlete_options(*zones, zones_athlete);

        std::filesystem::path log_directory{};
        jolteon::cli::LogOptions log_options{};
        auto * log = app.add_subcommand(
            "log", "Print the weekly training log of every activity under a folder");
        log->add_option("folder", log_directory, "Folder searched for FIT files, recursively")
            ->required();
        log->add_option("--weeks", log_options.weeks, "Print the last N weeks (default 12)");
        add_athlete_options(*log, log_options.athlete);

        jolteon::cli::SyncCommandOptions sync_options{};
        auto * sync = app.add_subcommand(
            "sync",
            "Fetch new activities from the Garmin Connect Personal API into a local folder");
        sync->add_option("--dir", sync_options.directory,
                         "Library folder (default data/activities)");
        sync->add_option("--limit", sync_options.limit,
                         "Download at most N new activities (default 20)");
        sync->add_option("--since", sync_options.since,
                         "Only activities from this date on, as YYYY-MM-DD");
        sync->add_flag(
            "--full", sync_options.full,
            "Walk the whole list instead of stopping at the first page with nothing new");
        sync->add_option("--key-file", sync_options.key_file,
                         "File holding the API key, read instead of GARMIN_PERSONAL_API_KEY");

        try
        {
            app.parse(argc, argv);
        }
        catch(const CLI::ParseError & error)
        {
            return app.exit(error) == 0 ? jolteon::cli::exit_success : jolteon::cli::exit_usage;
        }

        if(check->parsed())
        {
            return jolteon::cli::check(check_paths, std::cout, std::cerr);
        }
        if(dump->parsed())
        {
            return jolteon::cli::dump(dump_path, dump_options, std::cout, std::cerr);
        }
        if(info->parsed())
        {
            return jolteon::cli::info(info_path, info_options, std::cout, std::cerr);
        }
        if(laps->parsed())
        {
            return jolteon::cli::laps(laps_path, std::cout, std::cerr);
        }
        if(records->parsed())
        {
            const auto format = records_format == "csv" ? jolteon::cli::RecordFormat::csv
                                                        : jolteon::cli::RecordFormat::table;
            return jolteon::cli::records(records_path, format, std::cout, std::cerr);
        }
        if(summary->parsed())
        {
            return jolteon::cli::summary(summary_path, summary_athlete, std::cout, std::cerr);
        }
        if(splits->parsed())
        {
            return jolteon::cli::splits(splits_path, splits_every_m, std::cout, std::cerr);
        }
        if(best->parsed())
        {
            return jolteon::cli::best(best_path, std::cout, std::cerr);
        }
        if(zones->parsed())
        {
            return jolteon::cli::zones(zones_path, zones_athlete, std::cout, std::cerr);
        }
        if(log->parsed())
        {
            return jolteon::cli::training_log(log_directory, log_options, std::cout, std::cerr);
        }
        if(sync->parsed())
        {
            const std::string key_variable{jolteon::cli::api_key_variable};
            const auto key = jolteon::cli::resolve_api_key(sync_options.key_file,
                                                           std::getenv(key_variable.c_str()));
            if(!key.has_value())
            {
                std::println(std::cerr, "{}", key.error());
                return jolteon::cli::exit_usage;
            }
            return jolteon::cli::sync(
                sync_options, *key,
                std::make_unique<jolteon::garmin::CurlHttpClient>(jolteon::garmin::CurlOptions{}),
                [](std::chrono::milliseconds pause) { std::this_thread::sleep_for(pause); },
                std::cout, std::cerr);
        }
        std::print("{}", app.help());
        return jolteon::cli::exit_success;
    }

    void report_fatal(const char * message) noexcept
    {
        static_cast<void>(std::fputs("jolteon: ", stderr));
        static_cast<void>(std::fputs(message, stderr));
        static_cast<void>(std::fputs("\n", stderr));
    }
}

int main(int argc, char ** argv)
{
    try
    {
        return run(argc, argv);
    }
    catch(const std::exception & error)
    {
        report_fatal(error.what());
    }
    catch(...)
    {
        report_fatal("unknown error");
    }
    return jolteon::cli::exit_failure;
}
