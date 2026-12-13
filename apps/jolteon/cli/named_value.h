#pragma once

#include <string>
#include <string_view>

#include "jolteon/fit/value.h"
#include "jolteon/profile/profile.h"

namespace jolteon::cli
{
    inline constexpr std::string_view hidden_text{"hidden"};

    [[nodiscard]] bool is_serial_number(const profile::FieldInfo & info);
    [[nodiscard]] std::string named_value(const fit::Value & value,
                                          const profile::FieldInfo & info);
}
