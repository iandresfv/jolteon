#include "jolteon/support/version.h"

#include <format>
#include <string>
#include <string_view>

namespace jolteon::support
{
    std::string_view version()
    {
        return JOLTEON_VERSION;
    }

    std::string version_line()
    {
        return std::format("jolteon {}", version());
    }
}
