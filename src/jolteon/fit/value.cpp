#include "jolteon/fit/value.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

#include "jolteon/fit/base_type.h"
#include "jolteon/support/byte_reader.h"

namespace jolteon::fit
{
    namespace
    {
        using support::ByteReader;
        using support::Endian;
        using support::ReadError;

        constexpr std::uint8_t one_byte{1};
        constexpr std::uint8_t two_bytes{2};
        constexpr std::uint8_t four_bytes{4};
        constexpr std::byte invalid_byte{0xFF};
        constexpr unsigned char first_printable{0x20};
        constexpr unsigned char delete_character{0x7F};

        std::expected<std::uint64_t, ReadError> read_bits(ByteReader & reader, std::uint8_t size,
                                                          Endian order)
        {
            const auto widen = [](auto narrow) { return std::uint64_t{narrow}; };
            switch(size)
            {
            case one_byte:
                return reader.read<std::uint8_t>(order).transform(widen);
            case two_bytes:
                return reader.read<std::uint16_t>(order).transform(widen);
            case four_bytes:
                return reader.read<std::uint32_t>(order).transform(widen);
            default:
                return reader.read<std::uint64_t>(order);
            }
        }

        std::int64_t sign_extend(std::uint64_t bits, std::uint8_t size)
        {
            switch(size)
            {
            case one_byte:
                return std::bit_cast<std::int8_t>(static_cast<std::uint8_t>(bits));
            case two_bytes:
                return std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(bits));
            case four_bytes:
                return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(bits));
            default:
                return std::bit_cast<std::int64_t>(bits);
            }
        }

        double to_double(std::uint64_t bits, std::uint8_t size)
        {
            if(size == four_bytes)
            {
                return double{std::bit_cast<float>(static_cast<std::uint32_t>(bits))};
            }
            return std::bit_cast<double>(bits);
        }

        Element to_element(const BaseTypeInfo & type, std::uint64_t bits)
        {
            if(type.kind == BaseKind::floating_point)
            {
                const double number{to_double(bits, type.size)};
                return std::isnan(number) ? Element{Absent{}} : Element{number};
            }
            if(bits == type.invalid)
            {
                return Absent{};
            }
            if(type.kind == BaseKind::signed_integer)
            {
                return sign_extend(bits, type.size);
            }
            return bits;
        }

        struct ElementToValue
        {
            Value operator()(const Absent & absent) const
            {
                return absent;
            }
            Value operator()(std::int64_t number) const
            {
                return number;
            }
            Value operator()(std::uint64_t number) const
            {
                return number;
            }
            Value operator()(double number) const
            {
                return number;
            }
            Value operator()(const std::string & text) const
            {
                return text;
            }
        };

        bool element_is_absent(const Element & element)
        {
            return std::holds_alternative<Absent>(element);
        }

        Value from_elements(Array elements)
        {
            if(elements.size() == 1)
            {
                return std::visit(ElementToValue{}, elements.front());
            }
            if(std::ranges::all_of(elements, element_is_absent))
            {
                return Absent{};
            }
            return elements;
        }

        Value text_value(std::span<const std::byte> raw)
        {
            auto text =
                raw |
                std::views::transform([](std::byte next) { return static_cast<char>(next); }) |
                std::ranges::to<std::string>();
            const auto last = text.find_last_not_of('\0');
            if(last == std::string::npos)
            {
                return Absent{};
            }
            text.erase(last + 1);
            return from_elements(
                text | std::views::split('\0') |
                std::views::transform([](auto && part)
                                      { return Element{std::ranges::to<std::string>(part)}; }) |
                std::ranges::to<Array>());
        }

        Value byte_value(std::span<const std::byte> raw)
        {
            if(std::ranges::all_of(raw, [](std::byte next) { return next == invalid_byte; }))
            {
                return Absent{};
            }
            return Bytes(raw.begin(), raw.end());
        }

        std::expected<Value, ReadError> read_numbers(ByteReader & section,
                                                     const BaseTypeInfo & type, Endian order)
        {
            Array elements{};
            elements.reserve(section.remaining() / type.size);
            while(section.remaining() >= type.size)
            {
                const auto bits = read_bits(section, type.size, order);
                if(!bits.has_value())
                {
                    return std::unexpected{bits.error()};
                }
                elements.push_back(to_element(type, *bits));
            }
            return from_elements(std::move(elements));
        }

        struct Utf8Lead
        {
            unsigned char first_low{};
            unsigned char first_high{};
            unsigned char second_low{};
            unsigned char second_high{};
            std::size_t length{};
        };

        constexpr unsigned char continuation_low{0x80};
        constexpr unsigned char continuation_high{0xBF};

        constexpr std::array utf8_leads{
            Utf8Lead{.first_low = 0xC2,
                     .first_high = 0xDF,
                     .second_low = 0x80,
                     .second_high = 0xBF,
                     .length = 2},
            Utf8Lead{.first_low = 0xE0,
                     .first_high = 0xE0,
                     .second_low = 0xA0,
                     .second_high = 0xBF,
                     .length = 3},
            Utf8Lead{.first_low = 0xE1,
                     .first_high = 0xEC,
                     .second_low = 0x80,
                     .second_high = 0xBF,
                     .length = 3},
            Utf8Lead{.first_low = 0xED,
                     .first_high = 0xED,
                     .second_low = 0x80,
                     .second_high = 0x9F,
                     .length = 3},
            Utf8Lead{.first_low = 0xEE,
                     .first_high = 0xEF,
                     .second_low = 0x80,
                     .second_high = 0xBF,
                     .length = 3},
            Utf8Lead{.first_low = 0xF0,
                     .first_high = 0xF0,
                     .second_low = 0x90,
                     .second_high = 0xBF,
                     .length = 4},
            Utf8Lead{.first_low = 0xF1,
                     .first_high = 0xF3,
                     .second_low = 0x80,
                     .second_high = 0xBF,
                     .length = 4},
            Utf8Lead{.first_low = 0xF4,
                     .first_high = 0xF4,
                     .second_low = 0x80,
                     .second_high = 0x8F,
                     .length = 4},
        };

        unsigned char code_at(std::string_view text, std::size_t at)
        {
            return static_cast<unsigned char>(text.at(at));
        }

        bool between(unsigned char code, unsigned char low, unsigned char high)
        {
            return code >= low && code <= high;
        }

        std::size_t utf8_length(std::string_view text, std::size_t at)
        {
            const unsigned char lead = code_at(text, at);
            const auto * const found = std::ranges::find_if(
                utf8_leads, [lead](const Utf8Lead & candidate)
                { return between(lead, candidate.first_low, candidate.first_high); });
            if(found == utf8_leads.end() || at + found->length > text.size() ||
               !between(code_at(text, at + 1), found->second_low, found->second_high))
            {
                return 0;
            }
            for(std::size_t next{at + 2}; next < at + found->length; ++next)
            {
                if(!between(code_at(text, next), continuation_low, continuation_high))
                {
                    return 0;
                }
            }
            return found->length;
        }

        std::string quote(const std::string & text)
        {
            return std::format("\"{}\"", escape_text(text));
        }
    }

    std::string escape_text(std::string_view text)
    {
        std::string out{};
        std::size_t at{0};
        while(at < text.size())
        {
            const unsigned char code = code_at(text, at);
            if(code >= continuation_low)
            {
                const std::size_t length = utf8_length(text, at);
                if(length == 0)
                {
                    out += std::format("\\x{:02x}", code);
                    ++at;
                }
                else
                {
                    out += text.substr(at, length);
                    at += length;
                }
                continue;
            }
            if(code == '"' || code == '\\')
            {
                out += '\\';
                out += static_cast<char>(code);
            }
            else if(code < first_printable || code == delete_character)
            {
                out += std::format("\\x{:02x}", code);
            }
            else
            {
                out += static_cast<char>(code);
            }
            ++at;
        }
        return out;
    }

    std::expected<Value, ReadError> read_value(ByteReader & reader, BaseType type,
                                               std::uint8_t size, Endian order)
    {
        const auto & declared = info(type);
        if(declared.kind == BaseKind::string)
        {
            return reader.read_bytes(size).transform(text_value);
        }
        if(declared.kind == BaseKind::byte)
        {
            return reader.read_bytes(size).transform(byte_value);
        }

        const auto & element_type = size % declared.size == 0 ? declared : info(BaseType::uint8);
        auto section = reader.read_section(size);
        if(!section.has_value())
        {
            return std::unexpected{section.error()};
        }
        return read_numbers(*section, element_type, order);
    }

    bool is_absent(const Value & value)
    {
        return std::holds_alternative<Absent>(value);
    }

    std::string ValueFormatter::operator()([[maybe_unused]] const Absent & absent) const
    {
        return "-";
    }

    std::string ValueFormatter::operator()(std::int64_t number) const
    {
        return std::format("{}", number);
    }

    std::string ValueFormatter::operator()(std::uint64_t number) const
    {
        return std::format("{}", number);
    }

    std::string ValueFormatter::operator()(double number) const
    {
        return exact_floats ? std::format("{:.17g}", number) : std::format("{}", number);
    }

    std::string ValueFormatter::operator()(const std::string & text) const
    {
        return quote(text);
    }

    std::string ValueFormatter::operator()(const Bytes & bytes) const
    {
        std::string out{"0x"};
        for(const std::byte next : bytes)
        {
            out += std::format("{:02x}", std::to_integer<unsigned int>(next));
        }
        return out;
    }

    std::string ValueFormatter::operator()(const Array & array) const
    {
        std::string out{"["};
        for(const Element & element : array)
        {
            if(out.size() > 1)
            {
                out += ',';
            }
            out += std::visit(*this, element);
        }
        out += ']';
        return out;
    }

    std::string format_value(const Value & value)
    {
        return std::visit(ValueFormatter{}, value);
    }

    std::string canonical_value(const Value & value)
    {
        return std::visit(ValueFormatter{.exact_floats = true}, value);
    }
}
