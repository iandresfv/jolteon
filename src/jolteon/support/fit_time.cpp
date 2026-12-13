#include "jolteon/support/fit_time.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <format>
#include <string>

namespace jolteon::support
{
    std::chrono::sys_seconds from_fit_time(std::uint32_t fit_seconds)
    {
        return std::chrono::sys_seconds{std::chrono::seconds{fit_seconds} + fit_epoch_offset};
    }

    std::chrono::local_seconds from_fit_local_time(std::uint32_t fit_seconds)
    {
        return std::chrono::local_seconds{std::chrono::seconds{fit_seconds} + fit_epoch_offset};
    }

    std::string format_time(std::chrono::sys_seconds time)
    {
        return std::format("{:%Y-%m-%dT%H:%M:%S}Z", time);
    }

    std::string format_duration(double seconds)
    {
        constexpr std::int64_t seconds_per_minute{60};
        constexpr std::int64_t seconds_per_hour{3600};
        const auto rounded = static_cast<std::int64_t>(std::llround(std::abs(seconds)));
        const auto * const sign = seconds < 0 && rounded > 0 ? "-" : "";
        const std::int64_t hours{rounded / seconds_per_hour};
        const std::int64_t minutes{(rounded % seconds_per_hour) / seconds_per_minute};
        const std::int64_t secs{rounded % seconds_per_minute};
        if(hours > 0)
        {
            return std::format("{}{}:{:02}:{:02}", sign, hours, minutes, secs);
        }
        return std::format("{}{}:{:02}", sign, minutes, secs);
    }
}
