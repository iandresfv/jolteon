#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace jolteon::test
{
    struct Fixture
    {
        std::string name{};
        std::vector<std::byte> bytes{};
    };

    [[nodiscard]] std::vector<Fixture> fixtures();
}
