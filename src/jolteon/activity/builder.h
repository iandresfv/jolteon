#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>

#include "jolteon/activity/activity.h"
#include "jolteon/fit/decoder.h"

namespace jolteon::activity
{
    enum class BuildErrorCode : std::uint8_t
    {
        no_file_id,
        not_an_activity,
    };

    struct BuildError
    {
        BuildErrorCode code{};
        std::optional<std::uint8_t> file_type{};

        bool operator==(const BuildError &) const = default;
    };

    [[nodiscard]] std::string describe(const BuildError & error);

    [[nodiscard]] std::expected<Activity, BuildError> build(const fit::File & file);
}
