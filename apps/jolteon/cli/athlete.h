#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "jolteon/metrics/athlete.h"

namespace jolteon::cli
{
    inline constexpr std::string_view default_athlete_file{"data/athlete.conf"};

    struct AthleteOptions
    {
        std::optional<int> max_heart_rate_bpm{};
        std::optional<int> resting_heart_rate_bpm{};
        std::optional<std::string> sex{};
        std::optional<std::string> file{};
    };

    [[nodiscard]] std::expected<metrics::Athlete, std::string>
    resolve_athlete(const AthleteOptions & options);
}
