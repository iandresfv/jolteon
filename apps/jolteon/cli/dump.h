#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <ostream>
#include <vector>

#include "jolteon/fit/decoder.h"

namespace jolteon::cli
{
    struct DumpOptions
    {
        std::optional<std::uint16_t> message{};
        std::optional<std::size_t> limit{};
        bool canonical{};
        bool raw{};
        bool show_serial{};
    };

    void print_dump(const std::vector<fit::File> & files, const DumpOptions & options,
                    std::ostream & out);

    [[nodiscard]] int dump(const std::filesystem::path & path, const DumpOptions & options,
                           std::ostream & out, std::ostream & err);
}
