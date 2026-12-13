#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace jolteon::support
{
    inline constexpr std::chrono::seconds fit_epoch_offset{631065600};

    [[nodiscard]] std::chrono::sys_seconds from_fit_time(std::uint32_t fit_seconds);
    [[nodiscard]] std::chrono::local_seconds from_fit_local_time(std::uint32_t fit_seconds);

    [[nodiscard]] std::string format_time(std::chrono::sys_seconds time);
    [[nodiscard]] std::string format_duration(double seconds);
}
