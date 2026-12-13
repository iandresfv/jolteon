#pragma once

#include <cstdint>
#include <filesystem>
#include <ostream>

#include "jolteon/activity/activity.h"

namespace jolteon::cli
{
    enum class RecordFormat : std::uint8_t
    {
        table,
        csv,
    };

    void print_records(const activity::Activity & activity, RecordFormat format,
                       std::ostream & out);

    [[nodiscard]] int records(const std::filesystem::path & path, RecordFormat format,
                              std::ostream & out, std::ostream & err);
}
