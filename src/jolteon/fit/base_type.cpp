#include "jolteon/fit/base_type.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

namespace jolteon::fit
{
    namespace
    {
        using enum BaseType;
        constexpr BaseKind unsigned_kind{BaseKind::unsigned_integer};
        constexpr BaseKind signed_kind{BaseKind::signed_integer};
        constexpr BaseKind float_kind{BaseKind::floating_point};
        constexpr BaseKind text_kind{BaseKind::string};
        constexpr BaseKind byte_kind{BaseKind::byte};

        constexpr std::array<BaseTypeInfo, 17> base_types{{
            {.type = enumeration,
             .name = "enum",
             .size = 1,
             .kind = unsigned_kind,
             .invalid = 0xFF},
            {.type = sint8, .name = "sint8", .size = 1, .kind = signed_kind, .invalid = 0x7F},
            {.type = uint8, .name = "uint8", .size = 1, .kind = unsigned_kind, .invalid = 0xFF},
            {.type = sint16, .name = "sint16", .size = 2, .kind = signed_kind, .invalid = 0x7FFF},
            {.type = uint16, .name = "uint16", .size = 2, .kind = unsigned_kind, .invalid = 0xFFFF},
            {.type = sint32,
             .name = "sint32",
             .size = 4,
             .kind = signed_kind,
             .invalid = 0x7FFFFFFF},
            {.type = uint32,
             .name = "uint32",
             .size = 4,
             .kind = unsigned_kind,
             .invalid = 0xFFFFFFFF},
            {.type = string, .name = "string", .size = 1, .kind = text_kind, .invalid = 0x00},
            {.type = float32,
             .name = "float32",
             .size = 4,
             .kind = float_kind,
             .invalid = 0xFFFFFFFF},
            {.type = float64,
             .name = "float64",
             .size = 8,
             .kind = float_kind,
             .invalid = 0xFFFFFFFFFFFFFFFF},
            {.type = uint8z, .name = "uint8z", .size = 1, .kind = unsigned_kind, .invalid = 0x00},
            {.type = uint16z,
             .name = "uint16z",
             .size = 2,
             .kind = unsigned_kind,
             .invalid = 0x0000},
            {.type = uint32z,
             .name = "uint32z",
             .size = 4,
             .kind = unsigned_kind,
             .invalid = 0x00000000},
            {.type = byte, .name = "byte", .size = 1, .kind = byte_kind, .invalid = 0xFF},
            {.type = sint64,
             .name = "sint64",
             .size = 8,
             .kind = signed_kind,
             .invalid = 0x7FFFFFFFFFFFFFFF},
            {.type = uint64,
             .name = "uint64",
             .size = 8,
             .kind = unsigned_kind,
             .invalid = 0xFFFFFFFFFFFFFFFF},
            {.type = uint64z,
             .name = "uint64z",
             .size = 8,
             .kind = unsigned_kind,
             .invalid = 0x0000000000000000},
        }};
    }

    std::optional<BaseTypeInfo> find_base_type(std::uint8_t base_type_byte)
    {
        const std::size_t number{static_cast<std::size_t>(base_type_byte & base_type_number_mask)};
        if(number >= base_types.size())
        {
            return std::nullopt;
        }
        return base_types.at(number);
    }

    const BaseTypeInfo & info(BaseType type)
    {
        return base_types.at(std::to_underlying(type));
    }

    std::string_view name(BaseType type)
    {
        return info(type).name;
    }
}
