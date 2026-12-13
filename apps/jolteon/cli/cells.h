#pragma once

#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace jolteon::cli
{
    inline constexpr std::string_view missing_text{"-"};

    template <typename T> [[nodiscard]] std::string cell(const std::optional<T> & value)
    {
        if(!value.has_value())
        {
            return std::string{missing_text};
        }
        return std::format("{}", *value);
    }

    [[nodiscard]] std::string fixed(const std::optional<double> & value, int decimals);
    [[nodiscard]] std::string kilometres(const std::optional<double> & distance_m);
    [[nodiscard]] std::string pace(const std::optional<double> & speed_mps);
    [[nodiscard]] std::string duration(const std::optional<double> & seconds);
    [[nodiscard]] std::string enum_text(std::string_view type,
                                        const std::optional<std::uint8_t> & value);
}
