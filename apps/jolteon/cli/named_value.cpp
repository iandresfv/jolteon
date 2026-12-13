#include "jolteon/cli/named_value.h"

#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

#include "jolteon/fit/value.h"
#include "jolteon/profile/profile.h"
#include "jolteon/support/fit_time.h"
#include "jolteon/support/units.h"

namespace jolteon::cli
{
    namespace
    {
        std::string scaled_text(double raw, const profile::FieldInfo & info)
        {
            return std::format("{}", support::apply_scale(raw, info.scale, info.offset));
        }

        std::string integer_text(std::int64_t number, const profile::FieldInfo & info)
        {
            switch(info.kind)
            {
            case profile::FieldKind::semicircles:
                if(std::in_range<std::int32_t>(number))
                {
                    return std::format("{:.7f}", support::semicircles_to_degrees(
                                                     static_cast<std::int32_t>(number)));
                }
                break;
            case profile::FieldKind::date_time:
                if(std::in_range<std::uint32_t>(number))
                {
                    return support::format_time(
                        support::from_fit_time(static_cast<std::uint32_t>(number)));
                }
                break;
            case profile::FieldKind::local_date_time:
                if(std::in_range<std::uint32_t>(number))
                {
                    return std::format(
                        "{:%Y-%m-%dT%H:%M:%S}",
                        support::from_fit_local_time(static_cast<std::uint32_t>(number)));
                }
                break;
            case profile::FieldKind::enumeration:
                if(number >= 0)
                {
                    const auto name =
                        profile::enum_name(info.enum_type, static_cast<std::uint64_t>(number));
                    if(name.has_value())
                    {
                        return std::string{*name};
                    }
                }
                break;
            case profile::FieldKind::number:
            case profile::FieldKind::string:
                return scaled_text(static_cast<double>(number), info);
            }
            return std::format("{}", number);
        }

        std::string_view units_of(const profile::FieldInfo & info)
        {
            switch(info.kind)
            {
            case profile::FieldKind::number:
                return info.units;
            case profile::FieldKind::semicircles:
                return "deg";
            case profile::FieldKind::local_date_time:
                return "local";
            case profile::FieldKind::enumeration:
            case profile::FieldKind::date_time:
            case profile::FieldKind::string:
                break;
            }
            return {};
        }

        std::string with_units_of(const profile::FieldInfo & info, std::string text)
        {
            const std::string_view units = units_of(info);
            if(units.empty())
            {
                return text;
            }
            return std::format("{} {}", text, units);
        }

        struct ElementFormatter
        {
            profile::FieldInfo info{};

            std::string operator()(const fit::Absent & absent) const
            {
                return fit::format_value(fit::Value{absent});
            }

            std::string operator()(std::int64_t number) const
            {
                return integer_text(number, info);
            }

            std::string operator()(std::uint64_t number) const
            {
                if(std::in_range<std::int64_t>(number))
                {
                    return integer_text(static_cast<std::int64_t>(number), info);
                }
                return std::format("{}", number);
            }

            std::string operator()(double number) const
            {
                if(info.kind == profile::FieldKind::number)
                {
                    return scaled_text(number, info);
                }
                return std::format("{}", number);
            }

            std::string operator()(const std::string & text) const
            {
                return fit::format_value(fit::Value{text});
            }
        };

        struct NamedValueFormatter
        {
            profile::FieldInfo info{};

            std::string operator()(const fit::Absent & absent) const
            {
                return ElementFormatter{.info = info}(absent);
            }

            std::string operator()(std::int64_t number) const
            {
                return with_units_of(info, ElementFormatter{.info = info}(number));
            }

            std::string operator()(std::uint64_t number) const
            {
                return with_units_of(info, ElementFormatter{.info = info}(number));
            }

            std::string operator()(double number) const
            {
                return with_units_of(info, ElementFormatter{.info = info}(number));
            }

            std::string operator()(const std::string & text) const
            {
                return ElementFormatter{.info = info}(text);
            }

            std::string operator()(const fit::Bytes & bytes) const
            {
                return fit::format_value(fit::Value{bytes});
            }

            std::string operator()(const fit::Array & array) const
            {
                std::string text{"["};
                for(const fit::Element & element : array)
                {
                    if(text.size() > 1)
                    {
                        text += ",";
                    }
                    text += std::visit(ElementFormatter{.info = info}, element);
                }
                return with_units_of(info, text + "]");
            }
        };
    }

    bool is_serial_number(const profile::FieldInfo & info)
    {
        return info.name == "serial_number";
    }

    std::string named_value(const fit::Value & value, const profile::FieldInfo & info)
    {
        return std::visit(NamedValueFormatter{.info = info}, value);
    }
}
