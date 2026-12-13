#include "jolteon/metrics/athlete.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "jolteon/support/config.h"

namespace jolteon::metrics
{
    namespace
    {
        constexpr std::string_view max_key{"max_hr"};
        constexpr std::string_view rest_key{"rest_hr"};
        constexpr std::string_view sex_key{"sex"};
        constexpr std::string_view zones_key{"zones"};
        constexpr std::array known_keys{max_key, rest_key, sex_key, zones_key};

        std::expected<std::uint8_t, std::string> heart_rate(std::int64_t value)
        {
            if(value <= 0 || !std::in_range<std::uint8_t>(value))
            {
                return std::unexpected{
                    std::format("{} is not a heart rate in beats per minute", value)};
            }
            return static_cast<std::uint8_t>(value);
        }

        std::expected<std::optional<std::uint8_t>, support::ConfigError>
        heart_rate_entry(const support::Config & config, std::string_view key)
        {
            const auto value = config.integer(key);
            if(!value.has_value())
            {
                return std::unexpected{value.error()};
            }
            if(!value->has_value())
            {
                return std::optional<std::uint8_t>{};
            }
            const auto bpm = heart_rate(**value);
            if(!bpm.has_value())
            {
                const std::size_t line =
                    config.entry(key)
                        .transform([](const support::ConfigEntry & entry) { return entry.line; })
                        .value_or(0);
                return std::unexpected{support::ConfigError{
                    .line = line, .message = std::format("{}: {}", key, bpm.error())}};
            }
            return std::optional<std::uint8_t>{*bpm};
        }

        std::expected<std::optional<Sex>, support::ConfigError>
        sex_entry(const support::Config & config)
        {
            const auto found = config.entry(sex_key);
            if(!found.has_value())
            {
                return std::optional<Sex>{};
            }
            if(found->value == "male")
            {
                return std::optional<Sex>{Sex::male};
            }
            if(found->value == "female")
            {
                return std::optional<Sex>{Sex::female};
            }
            return std::unexpected{support::ConfigError{
                .line = found->line,
                .message = std::format("sex: expected male or female, not {}", found->value)}};
        }

        std::expected<std::vector<std::uint8_t>, support::ConfigError>
        zones_entry(const support::Config & config)
        {
            const auto found = config.entry(zones_key);
            if(!found.has_value())
            {
                return std::vector<std::uint8_t>{};
            }
            const support::ConfigError error{
                .line = found->line,
                .message = "zones: expected rising heart rates separated by commas, like 120, 140"};
            std::vector<std::uint8_t> bounds{};
            for(const auto part : found->value | std::views::split(','))
            {
                const auto value = support::parse_integer(support::trim(std::string_view{part}));
                if(!value.has_value())
                {
                    return std::unexpected{error};
                }
                const auto bpm = heart_rate(*value);
                if(!bpm.has_value() || (!bounds.empty() && *bpm <= bounds.back()))
                {
                    return std::unexpected{error};
                }
                bounds.push_back(*bpm);
            }
            return bounds;
        }
    }

    std::expected<Athlete, support::ConfigError> athlete_from(const support::Config & config)
    {
        if(const auto unknown = config.unknown_key(known_keys); unknown.has_value())
        {
            return std::unexpected{*unknown};
        }
        const auto max = heart_rate_entry(config, max_key);
        if(!max.has_value())
        {
            return std::unexpected{max.error()};
        }
        const auto rest = heart_rate_entry(config, rest_key);
        if(!rest.has_value())
        {
            return std::unexpected{rest.error()};
        }
        const auto sex = sex_entry(config);
        if(!sex.has_value())
        {
            return std::unexpected{sex.error()};
        }
        const auto zones = zones_entry(config);
        if(!zones.has_value())
        {
            return std::unexpected{zones.error()};
        }
        return Athlete{.max_heart_rate_bpm = *max,
                       .resting_heart_rate_bpm = *rest,
                       .sex = *sex,
                       .zone_upper_bpm = *zones};
    }

    std::vector<std::uint8_t> zone_bounds(const Athlete & athlete)
    {
        if(!athlete.zone_upper_bpm.empty())
        {
            return athlete.zone_upper_bpm;
        }
        if(!athlete.max_heart_rate_bpm.has_value())
        {
            return {};
        }
        const double max_bpm = *athlete.max_heart_rate_bpm;
        return default_zone_fractions |
               std::views::transform(
                   [max_bpm](double fraction)
                   { return static_cast<std::uint8_t>(std::lround(max_bpm * fraction)); }) |
               std::ranges::to<std::vector>();
    }
}
