#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "jolteon/fit/base_type.h"
#include "jolteon/support/byte_reader.h"

namespace jolteon::fit
{
    struct Absent
    {
        bool operator==(const Absent &) const = default;
    };

    using Bytes = std::vector<std::byte>;
    using Element = std::variant<Absent, std::int64_t, std::uint64_t, double, std::string>;
    using Array = std::vector<Element>;
    using Value =
        std::variant<Absent, std::int64_t, std::uint64_t, double, std::string, Bytes, Array>;

    [[nodiscard]] std::expected<Value, support::ReadError> read_value(support::ByteReader & reader,
                                                                      BaseType type,
                                                                      std::uint8_t size,
                                                                      support::Endian order);

    [[nodiscard]] bool is_absent(const Value & value);

    struct ValueFormatter
    {
        bool exact_floats{};

        std::string operator()(const Absent & absent) const;
        std::string operator()(std::int64_t number) const;
        std::string operator()(std::uint64_t number) const;
        std::string operator()(double number) const;
        std::string operator()(const std::string & text) const;
        std::string operator()(const Bytes & bytes) const;
        std::string operator()(const Array & array) const;
    };

    [[nodiscard]] std::string escape_text(std::string_view text);
    [[nodiscard]] std::string format_value(const Value & value);
    [[nodiscard]] std::string canonical_value(const Value & value);
}
