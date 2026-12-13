#include "jolteon/support/config.h"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace jolteon::support
{
    namespace
    {
        constexpr std::string_view blanks{" \t\r\n"};
        constexpr char comment_mark{'#'};

        std::string_view without_comment(std::string_view line)
        {
            return line.substr(0, line.find(comment_mark));
        }
    }

    std::string_view trim(std::string_view text)
    {
        const auto first = text.find_first_not_of(blanks);
        if(first == std::string_view::npos)
        {
            return {};
        }
        const auto last = text.find_last_not_of(blanks);
        return text.substr(first, last - first + 1);
    }

    std::string describe(const ConfigError & error)
    {
        return std::format("line {}: {}", error.line, error.message);
    }

    std::expected<std::int64_t, std::string> parse_integer(std::string_view text)
    {
        std::int64_t value{};
        const char * const begin = std::to_address(text.begin());
        const char * const end = std::to_address(text.end());
        const auto [stop, error] = std::from_chars(begin, end, value);
        if(text.empty() || error != std::errc{} || stop != end)
        {
            return std::unexpected{std::format("{} is not a whole number", text)};
        }
        return value;
    }

    std::expected<Config, ConfigError> Config::parse(std::string_view text)
    {
        Config config{};
        std::size_t line_number{0};
        for(const auto raw_line : text | std::views::split('\n'))
        {
            ++line_number;
            const std::string_view line = trim(without_comment(std::string_view{raw_line}));
            if(line.empty())
            {
                continue;
            }
            const auto equals = line.find('=');
            const std::string_view key = trim(line.substr(0, equals));
            if(equals == std::string_view::npos || key.empty())
            {
                return std::unexpected{
                    ConfigError{.line = line_number, .message = "expected key = value"}};
            }
            if(config.entry(key).has_value())
            {
                return std::unexpected{ConfigError{.line = line_number,
                                                   .message = std::format("{} is set twice", key)}};
            }
            config.entries.push_back(
                ConfigEntry{.key = std::string{key},
                            .value = std::string{trim(line.substr(equals + 1))},
                            .line = line_number});
        }
        return config;
    }

    std::optional<ConfigEntry> Config::entry(std::string_view key) const
    {
        const auto found = std::ranges::find(entries, key, &ConfigEntry::key);
        if(found == entries.end())
        {
            return std::nullopt;
        }
        return *found;
    }

    std::expected<std::optional<std::int64_t>, ConfigError>
    Config::integer(std::string_view key) const
    {
        const auto found = entry(key);
        if(!found.has_value())
        {
            return std::optional<std::int64_t>{};
        }
        const auto value = parse_integer(found->value);
        if(!value.has_value())
        {
            return std::unexpected{ConfigError{
                .line = found->line, .message = std::format("{}: {}", key, value.error())}};
        }
        return std::optional<std::int64_t>{*value};
    }

    std::optional<ConfigError> Config::unknown_key(std::span<const std::string_view> known) const
    {
        for(const ConfigEntry & next : entries)
        {
            if(!std::ranges::contains(known, std::string_view{next.key}))
            {
                return ConfigError{.line = next.line,
                                   .message = std::format("unknown key {}", next.key)};
            }
        }
        return std::nullopt;
    }
}
