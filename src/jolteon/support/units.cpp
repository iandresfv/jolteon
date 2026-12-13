#include "jolteon/support/units.h"

#include <cstdint>
#include <format>
#include <optional>
#include <string>

#include "jolteon/support/fit_time.h"

namespace jolteon::support
{
    double semicircles_to_degrees(std::int32_t semicircles)
    {
        constexpr double degrees_per_semicircle{180.0 / 2147483648.0};
        return semicircles * degrees_per_semicircle;
    }

    double apply_scale(double raw, double scale, double offset)
    {
        return (raw - (offset * scale)) / scale;
    }

    std::optional<double> pace_s_per_km(double speed_mps)
    {
        if(!(speed_mps > 0.0))
        {
            return std::nullopt;
        }
        return metres_per_kilometre / speed_mps;
    }

    std::string format_pace(double seconds_per_km)
    {
        return std::format("{} /km", format_duration(seconds_per_km));
    }
}
