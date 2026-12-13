#pragma once

#include <filesystem>
#include <ostream>
#include <vector>

namespace jolteon::cli
{
    [[nodiscard]] int check(const std::vector<std::filesystem::path> & paths, std::ostream & out,
                            std::ostream & err);
}
