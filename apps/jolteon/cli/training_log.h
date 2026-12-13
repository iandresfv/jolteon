#pragma once

#include <cstddef>
#include <filesystem>
#include <ostream>

#include "jolteon/cli/athlete.h"
#include "jolteon/metrics/training_log.h"

namespace jolteon::cli
{
    inline constexpr std::size_t default_log_weeks{12};

    struct LogOptions
    {
        std::size_t weeks{default_log_weeks};
        AthleteOptions athlete{};
    };

    void print_training_log(const metrics::TrainingLog & log, std::size_t weeks,
                            std::ostream & out);

    [[nodiscard]] int training_log(const std::filesystem::path & directory,
                                   const LogOptions & options, std::ostream & out,
                                   std::ostream & err);
}
