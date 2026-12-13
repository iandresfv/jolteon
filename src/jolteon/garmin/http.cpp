#include "jolteon/garmin/http.h"

#include <format>
#include <string>

namespace jolteon::garmin
{
    std::string describe(const HttpError & error)
    {
        return std::format("{}: {}", error.url, error.reason);
    }
}
