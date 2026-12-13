#include "jolteon/activity/fields.h"

#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "jolteon/fit/decoder.h"
#include "jolteon/fit/value.h"
#include "jolteon/profile/profile.h"
#include "jolteon/support/fit_time.h"
#include "jolteon/support/units.h"

namespace jolteon::activity
{
    namespace
    {
        struct IntegerOf
        {
            std::optional<std::int64_t> operator()(const fit::Absent & /*absent*/) const
            {
                return std::nullopt;
            }

            std::optional<std::int64_t> operator()(std::int64_t number) const
            {
                return number;
            }

            std::optional<std::int64_t> operator()(std::uint64_t number) const
            {
                if(number > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                {
                    return std::nullopt;
                }
                return static_cast<std::int64_t>(number);
            }

            std::optional<std::int64_t> operator()(double /*number*/) const
            {
                return std::nullopt;
            }

            std::optional<std::int64_t> operator()(const std::string & /*text*/) const
            {
                return std::nullopt;
            }

            std::optional<std::int64_t> operator()(const fit::Bytes & /*bytes*/) const
            {
                return std::nullopt;
            }

            std::optional<std::int64_t> operator()(const fit::Array & /*array*/) const
            {
                return std::nullopt;
            }
        };

        struct NumberOf
        {
            std::optional<double> operator()(const fit::Absent & /*absent*/) const
            {
                return std::nullopt;
            }

            std::optional<double> operator()(std::int64_t number) const
            {
                return static_cast<double>(number);
            }

            std::optional<double> operator()(std::uint64_t number) const
            {
                return static_cast<double>(number);
            }

            std::optional<double> operator()(double number) const
            {
                return number;
            }

            std::optional<double> operator()(const std::string & /*text*/) const
            {
                return std::nullopt;
            }

            std::optional<double> operator()(const fit::Bytes & /*bytes*/) const
            {
                return std::nullopt;
            }

            std::optional<double> operator()(const fit::Array & /*array*/) const
            {
                return std::nullopt;
            }
        };

        struct TextOf
        {
            std::optional<std::string> operator()(const fit::Absent & /*absent*/) const
            {
                return std::nullopt;
            }

            std::optional<std::string> operator()(std::int64_t /*number*/) const
            {
                return std::nullopt;
            }

            std::optional<std::string> operator()(std::uint64_t /*number*/) const
            {
                return std::nullopt;
            }

            std::optional<std::string> operator()(double /*number*/) const
            {
                return std::nullopt;
            }

            std::optional<std::string> operator()(const std::string & text) const
            {
                return text;
            }

            std::optional<std::string> operator()(const fit::Bytes & /*bytes*/) const
            {
                return std::nullopt;
            }

            std::optional<std::string> operator()(const fit::Array & /*array*/) const
            {
                return std::nullopt;
            }
        };

        double to_physical(const fit::Message & message, std::uint8_t number, double raw)
        {
            const auto info = profile::find_field(message.global_number, number);
            if(!info.has_value())
            {
                return raw;
            }
            return support::apply_scale(raw, info->scale, info->offset);
        }
    }

    std::optional<std::int64_t> integer_field(const fit::Message & message, std::uint8_t number)
    {
        const fit::Field * const field = fit::find_field(message, number);
        if(field == nullptr)
        {
            return std::nullopt;
        }
        return std::visit(IntegerOf{}, field->value);
    }

    std::optional<double> physical_field(const fit::Message & message, std::uint8_t number)
    {
        const fit::Field * const field = fit::find_field(message, number);
        if(field == nullptr)
        {
            return std::nullopt;
        }
        return std::visit(NumberOf{}, field->value)
            .transform([&message, number](double raw)
                       { return to_physical(message, number, raw); });
    }

    std::vector<double> physical_elements(const fit::Message & message, std::uint8_t number)
    {
        const fit::Field * const field = fit::find_field(message, number);
        if(field == nullptr)
        {
            return {};
        }
        const auto * const array = std::get_if<fit::Array>(&field->value);
        if(array == nullptr)
        {
            return physical_field(message, number)
                .transform([](double value) { return std::vector{value}; })
                .value_or(std::vector<double>{});
        }
        std::vector<double> values{};
        for(const fit::Element & element : *array)
        {
            if(const auto raw = std::visit(NumberOf{}, element); raw.has_value())
            {
                values.push_back(to_physical(message, number, *raw));
            }
        }
        return values;
    }

    std::optional<std::string> text_field(const fit::Message & message, std::uint8_t number)
    {
        const fit::Field * const field = fit::find_field(message, number);
        if(field == nullptr)
        {
            return std::nullopt;
        }
        return std::visit(TextOf{}, field->value);
    }

    std::optional<std::chrono::sys_seconds> time_field(const fit::Message & message,
                                                       std::uint8_t number)
    {
        return narrow_field<std::uint32_t>(message, number).transform(support::from_fit_time);
    }

    std::optional<double> degrees_field(const fit::Message & message, std::uint8_t number)
    {
        return narrow_field<std::int32_t>(message, number)
            .transform(support::semicircles_to_degrees);
    }
}
