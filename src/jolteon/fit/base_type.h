#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace jolteon::fit
{
    enum class BaseType : std::uint8_t
    {
        enumeration = 0,
        sint8 = 1,
        uint8 = 2,
        sint16 = 3,
        uint16 = 4,
        sint32 = 5,
        uint32 = 6,
        string = 7,
        float32 = 8,
        float64 = 9,
        uint8z = 10,
        uint16z = 11,
        uint32z = 12,
        byte = 13,
        sint64 = 14,
        uint64 = 15,
        uint64z = 16,
    };

    enum class BaseKind : std::uint8_t
    {
        unsigned_integer,
        signed_integer,
        floating_point,
        string,
        byte,
    };

    struct BaseTypeInfo
    {
        BaseType type{};
        std::string_view name{};
        std::uint8_t size{};
        BaseKind kind{};
        std::uint64_t invalid{};
    };

    inline constexpr std::uint8_t base_type_number_mask{0x1F};

    [[nodiscard]] std::optional<BaseTypeInfo> find_base_type(std::uint8_t base_type_byte);
    [[nodiscard]] const BaseTypeInfo & info(BaseType type);
    [[nodiscard]] std::string_view name(BaseType type);
}
