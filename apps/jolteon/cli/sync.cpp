#include "jolteon/cli/sync.h"

#include <chrono>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <ostream>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

#include "jolteon/cli/exit_code.h"
#include "jolteon/garmin/http.h"
#include "jolteon/garmin/personal_api.h"
#include "jolteon/garmin/sync.h"
#include "jolteon/library/activity_library.h"
#include "jolteon/library/read_file.h"
#include "jolteon/support/config.h"

namespace jolteon::cli
{
    namespace
    {
        constexpr std::string_view quotes{"\"'"};

        std::string unquoted(std::string_view value)
        {
            if(value.size() >= 2 && quotes.contains(value.front()) && value.back() == value.front())
            {
                value = value.substr(1, value.size() - 2);
            }
            return std::string{value};
        }

        std::string key_in(std::string_view text)
        {
            std::string first_line{};
            for(const auto raw : text | std::views::split('\n'))
            {
                const std::string_view line = support::trim(std::string_view{raw});
                if(line.empty() || line.starts_with('#'))
                {
                    continue;
                }
                const auto equals = line.find('=');
                if(equals != std::string_view::npos &&
                   support::trim(line.substr(0, equals)) == api_key_variable)
                {
                    return unquoted(support::trim(line.substr(equals + 1)));
                }
                if(first_line.empty() && equals == std::string_view::npos)
                {
                    first_line = std::string{line};
                }
            }
            return first_line;
        }

        std::expected<std::chrono::sys_days, std::string> parse_date(std::string_view text)
        {
            const auto failure =
                std::format("--since: expected a date like 2026-11-01, not {}", text);
            constexpr std::size_t date_length{10};
            constexpr std::size_t year_digits{4};
            constexpr std::size_t month_at{5};
            constexpr std::size_t day_at{8};
            constexpr std::size_t two_digits{2};
            if(text.size() != date_length || text.at(month_at - 1) != '-' ||
               text.at(day_at - 1) != '-')
            {
                return std::unexpected{failure};
            }
            const auto year = support::parse_integer(text.substr(0, year_digits));
            const auto month = support::parse_integer(text.substr(month_at, two_digits));
            const auto day = support::parse_integer(text.substr(day_at, two_digits));
            if(!year.has_value() || !month.has_value() || !day.has_value())
            {
                return std::unexpected{failure};
            }
            const std::chrono::year_month_day date{
                std::chrono::year{static_cast<int>(*year)},
                std::chrono::month{static_cast<unsigned>(*month)},
                std::chrono::day{static_cast<unsigned>(*day)}};
            if(!date.ok())
            {
                return std::unexpected{failure};
            }
            return std::chrono::sys_days{date};
        }
    }

    std::expected<std::string, std::string>
    resolve_api_key(const std::optional<std::string> & key_file, const char * from_environment)
    {
        if(key_file.has_value())
        {
            const auto bytes = library::read_file(*key_file);
            if(!bytes.has_value())
            {
                return std::unexpected{library::describe(bytes.error())};
            }
            std::string text{};
            for(const std::byte next : *bytes)
            {
                text.push_back(static_cast<char>(next));
            }
            std::string key = key_in(text);
            if(key.empty())
            {
                return std::unexpected{std::format("{}: holds no API key", *key_file)};
            }
            return key;
        }
        if(from_environment != nullptr && !support::trim(from_environment).empty())
        {
            return std::string{support::trim(from_environment)};
        }
        return std::unexpected{
            std::format("no API key: set {} or pass --key-file", api_key_variable)};
    }

    int sync(const SyncCommandOptions & options, std::string api_key,
             std::unique_ptr<garmin::HttpClient> http, const garmin::Wait & wait,
             std::ostream & out, std::ostream & err)
    {
        if(options.limit == 0)
        {
            std::println(err, "--limit: must be at least 1");
            return exit_usage;
        }
        garmin::SyncOptions sync_options{.limit = options.limit, .full = options.full};
        if(options.since.has_value())
        {
            const auto since = parse_date(*options.since);
            if(!since.has_value())
            {
                std::println(err, "{}", since.error());
                return exit_usage;
            }
            sync_options.since = *since;
        }
        auto library = library::ActivityLibrary::open(options.directory);
        if(!library.has_value())
        {
            std::println(err, "{}", library::describe(library.error()));
            return exit_failure;
        }
        garmin::PersonalApi api{std::move(http), std::move(api_key)};
        const garmin::SyncReport report = garmin::sync(api, *library, sync_options, wait);
        for(const std::filesystem::path & stored : report.stored)
        {
            std::println(out, "stored {}", stored.string());
        }
        for(const std::string & rejected : report.rejected)
        {
            std::println(err, "rejected {}", rejected);
        }
        std::println(out, "{} new, {} already present, {} rejected", report.stored.size(),
                     report.already_present, report.rejected.size());
        if(report.stopped_by.has_value())
        {
            std::println(err, "stopped: {}", *report.stopped_by);
            return exit_failure;
        }
        return exit_success;
    }
}
