#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "jolteon/fit/decoder.h"

namespace jolteon::activity
{
    [[nodiscard]] std::optional<std::int64_t> integer_field(const fit::Message & message,
                                                            std::uint8_t number);
    [[nodiscard]] std::optional<double> physical_field(const fit::Message & message,
                                                       std::uint8_t number);
    [[nodiscard]] std::vector<double> physical_elements(const fit::Message & message,
                                                        std::uint8_t number);
    [[nodiscard]] std::optional<std::string> text_field(const fit::Message & message,
                                                        std::uint8_t number);
    [[nodiscard]] std::optional<std::chrono::sys_seconds> time_field(const fit::Message & message,
                                                                     std::uint8_t number);
    [[nodiscard]] std::optional<double> degrees_field(const fit::Message & message,
                                                      std::uint8_t number);

    template <typename T>
    [[nodiscard]] std::optional<T> narrow_field(const fit::Message & message, std::uint8_t number)
    {
        const auto value = integer_field(message, number);
        if(!value.has_value() || !std::in_range<T>(*value))
        {
            return std::nullopt;
        }
        return static_cast<T>(*value);
    }
}
