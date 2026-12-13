#include "jolteon/cli/athlete.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "jolteon/library/read_file.h"
#include "jolteon/metrics/athlete.h"
#include "jolteon/support/config.h"

namespace jolteon::cli
{
    namespace
    {
        std::expected<metrics::Athlete, std::string>
        athlete_file(const std::filesystem::path & path)
        {
            const auto bytes = library::read_file(path);
            if(!bytes.has_value())
            {
                return std::unexpected{library::describe(bytes.error())};
            }
            std::string text(bytes->size(), '\0');
            std::ranges::transform(*bytes, text.begin(),
                                   [](std::byte value) { return static_cast<char>(value); });
            const auto config = support::Config::parse(text);
            if(!config.has_value())
            {
                return std::unexpected{
                    std::format("{}: {}", path.string(), support::describe(config.error()))};
            }
            auto athlete = metrics::athlete_from(*config);
            if(!athlete.has_value())
            {
                return std::unexpected{
                    std::format("{}: {}", path.string(), support::describe(athlete.error()))};
            }
            return std::move(*athlete);
        }

        std::expected<std::uint8_t, std::string> flag_bpm(int value, std::string_view flag)
        {
            if(value <= 0 || !std::in_range<std::uint8_t>(value))
            {
                return std::unexpected{
                    std::format("{}: {} is not a heart rate in beats per minute", flag, value)};
            }
            return static_cast<std::uint8_t>(value);
        }
    }

    std::expected<metrics::Athlete, std::string> resolve_athlete(const AthleteOptions & options)
    {
        const std::filesystem::path path{options.file.value_or(std::string{default_athlete_file})};
        std::error_code ignored{};
        metrics::Athlete athlete{};
        if(options.file.has_value() || std::filesystem::exists(path, ignored))
        {
            auto loaded = athlete_file(path);
            if(!loaded.has_value())
            {
                return std::unexpected{loaded.error()};
            }
            athlete = std::move(*loaded);
        }
        if(options.max_heart_rate_bpm.has_value())
        {
            const auto bpm = flag_bpm(*options.max_heart_rate_bpm, "--max-hr");
            if(!bpm.has_value())
            {
                return std::unexpected{bpm.error()};
            }
            athlete.max_heart_rate_bpm = *bpm;
        }
        if(options.resting_heart_rate_bpm.has_value())
        {
            const auto bpm = flag_bpm(*options.resting_heart_rate_bpm, "--rest-hr");
            if(!bpm.has_value())
            {
                return std::unexpected{bpm.error()};
            }
            athlete.resting_heart_rate_bpm = *bpm;
        }
        if(options.sex.has_value())
        {
            athlete.sex = *options.sex == "female" ? metrics::Sex::female : metrics::Sex::male;
        }
        return athlete;
    }
}
