#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "jolteon/support/config.h"

namespace jolteon::metrics
{
    enum class Sex : std::uint8_t
    {
        male,
        female,
    };

    struct Athlete
    {
        std::optional<std::uint8_t> max_heart_rate_bpm{};
        std::optional<std::uint8_t> resting_heart_rate_bpm{};
        std::optional<Sex> sex{};
        std::vector<std::uint8_t> zone_upper_bpm{};

        bool operator==(const Athlete &) const = default;
    };

    inline constexpr std::array default_zone_fractions{0.6, 0.7, 0.8, 0.9, 1.0};

    [[nodiscard]] std::expected<Athlete, support::ConfigError>
    athlete_from(const support::Config & config);
    [[nodiscard]] std::vector<std::uint8_t> zone_bounds(const Athlete & athlete);
}
