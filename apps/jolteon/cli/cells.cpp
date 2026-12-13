#include "jolteon/cli/cells.h"

#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

#include "jolteon/profile/profile.h"
#include "jolteon/support/fit_time.h"
#include "jolteon/support/units.h"

namespace jolteon::cli
{
    std::string fixed(const std::optional<double> & value, int decimals)
    {
        if(!value.has_value())
        {
            return std::string{missing_text};
        }
        return std::format("{:.{}f}", *value, decimals);
    }

    std::string kilometres(const std::optional<double> & distance_m)
    {
        if(!distance_m.has_value())
        {
            return std::string{missing_text};
        }
        return std::format("{:.2f} km", *distance_m / support::metres_per_kilometre);
    }

    std::string pace(const std::optional<double> & speed_mps)
    {
        const auto seconds_per_km = speed_mps.and_then(support::pace_s_per_km);
        if(!seconds_per_km.has_value())
        {
            return std::string{missing_text};
        }
        return support::format_pace(*seconds_per_km);
    }

    std::string duration(const std::optional<double> & seconds)
    {
        if(!seconds.has_value())
        {
            return std::string{missing_text};
        }
        return support::format_duration(*seconds);
    }

    std::string enum_text(std::string_view type, const std::optional<std::uint8_t> & value)
    {
        if(!value.has_value())
        {
            return std::string{missing_text};
        }
        const auto name = profile::enum_name(type, *value);
        return name.has_value() ? std::string{*name} : std::format("{}", *value);
    }
}
