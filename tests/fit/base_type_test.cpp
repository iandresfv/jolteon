#include <cstdint>
#include <optional>
#include <string_view>

#include <gtest/gtest.h>

#include "jolteon/fit/base_type.h"

using jolteon::fit::BaseType;
using jolteon::fit::find_base_type;

namespace
{
    void expect_row(std::uint8_t byte, BaseType type, std::string_view name, std::uint8_t size,
                    std::uint64_t invalid)
    {
        const auto found = find_base_type(byte);
        if(!found.has_value())
        {
            ADD_FAILURE() << "no base type for " << name;
            return;
        }
        EXPECT_EQ(found->type, type);
        EXPECT_EQ(found->name, name);
        EXPECT_EQ(found->size, size);
        EXPECT_EQ(found->invalid, invalid);
    }

    std::optional<BaseType> type_of(std::uint8_t byte)
    {
        return find_base_type(byte).transform([](const auto & found) { return found.type; });
    }
}

TEST(BaseTypeTable, HasEveryRowOfTheFormat)
{
    expect_row(0x00, BaseType::enumeration, "enum", 1, 0xFF);
    expect_row(0x01, BaseType::sint8, "sint8", 1, 0x7F);
    expect_row(0x02, BaseType::uint8, "uint8", 1, 0xFF);
    expect_row(0x83, BaseType::sint16, "sint16", 2, 0x7FFF);
    expect_row(0x84, BaseType::uint16, "uint16", 2, 0xFFFF);
    expect_row(0x85, BaseType::sint32, "sint32", 4, 0x7FFFFFFF);
    expect_row(0x86, BaseType::uint32, "uint32", 4, 0xFFFFFFFF);
    expect_row(0x07, BaseType::string, "string", 1, 0x00);
    expect_row(0x88, BaseType::float32, "float32", 4, 0xFFFFFFFF);
    expect_row(0x89, BaseType::float64, "float64", 8, 0xFFFFFFFFFFFFFFFF);
    expect_row(0x0A, BaseType::uint8z, "uint8z", 1, 0x00);
    expect_row(0x8B, BaseType::uint16z, "uint16z", 2, 0x0000);
    expect_row(0x8C, BaseType::uint32z, "uint32z", 4, 0x00000000);
    expect_row(0x0D, BaseType::byte, "byte", 1, 0xFF);
    expect_row(0x8E, BaseType::sint64, "sint64", 8, 0x7FFFFFFFFFFFFFFF);
    expect_row(0x8F, BaseType::uint64, "uint64", 8, 0xFFFFFFFFFFFFFFFF);
    expect_row(0x90, BaseType::uint64z, "uint64z", 8, 0x0000000000000000);
}

TEST(BaseTypeTable, IgnoresTheMultiByteFlag)
{
    EXPECT_EQ(type_of(0x04), BaseType::uint16);
    EXPECT_EQ(type_of(0x84), BaseType::uint16);
}

TEST(BaseTypeTable, KnowsNoNumberPastSixteen)
{
    EXPECT_FALSE(find_base_type(0x11).has_value());
    EXPECT_FALSE(find_base_type(0x1F).has_value());
    EXPECT_FALSE(find_base_type(0xFF).has_value());
}
