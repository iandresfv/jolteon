#pragma once

#include <cstddef>
#include <initializer_list>
#include <vector>

namespace jolteon::test
{
    [[nodiscard]] inline std::vector<std::byte> bytes(std::initializer_list<unsigned int> values)
    {
        std::vector<std::byte> result{};
        result.reserve(values.size());
        for(const unsigned int value : values)
        {
            result.push_back(static_cast<std::byte>(value));
        }
        return result;
    }
}
