#pragma once

#include <string>
#include <string_view>

namespace jolteon::support
{
    [[nodiscard]] std::string_view version();
    [[nodiscard]] std::string version_line();
}
