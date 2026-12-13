#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace jolteon::test
{
    inline std::filesystem::path write_text(const std::string & name, std::string_view text)
    {
        const auto path = std::filesystem::path{::testing::TempDir()} / name;
        std::ofstream output{path};
        output << text;
        return path;
    }
}
