#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace jolteon::support
{
    inline constexpr double metres_per_kilometre{1000.0};

    [[nodiscard]] double semicircles_to_degrees(std::int32_t semicircles);
    [[nodiscard]] double apply_scale(double raw, double scale, double offset);

    [[nodiscard]] std::optional<double> pace_s_per_km(double speed_mps);
    [[nodiscard]] std::string format_pace(double seconds_per_km);
}
