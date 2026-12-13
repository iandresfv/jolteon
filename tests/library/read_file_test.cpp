#include <filesystem>
#include <fstream>
#include <ios>
#include <string>

#include <gtest/gtest.h>

#include "jolteon/library/read_file.h"

#include "support/bytes.h"

using jolteon::library::read_file;
using jolteon::test::bytes;

namespace
{
    std::filesystem::path scratch(const std::string & name)
    {
        return std::filesystem::path{::testing::TempDir()} / name;
    }
}

TEST(ReadFile, ReturnsEveryByteOfTheFile)
{
    const auto path = scratch("jolteon_read_file_bytes.bin");
    {
        std::ofstream output{path, std::ios::binary};
        output << std::string{"\x0E\x00\xFF\x80", 4};
    }
    const auto read = read_file(path);
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(*read, bytes({0x0E, 0x00, 0xFF, 0x80}));
    std::filesystem::remove(path);
}

TEST(ReadFile, ReturnsNothingForAnEmptyFile)
{
    const auto path = scratch("jolteon_read_file_empty.bin");
    {
        const std::ofstream output{path, std::ios::binary};
    }
    const auto read = read_file(path);
    ASSERT_TRUE(read.has_value());
    EXPECT_TRUE(read->empty());
    std::filesystem::remove(path);
}

TEST(ReadFile, ReportsAMissingFileWithItsPath)
{
    const auto path = scratch("jolteon_read_file_missing.bin");
    const auto read = read_file(path);
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error().path, path.string());
    EXPECT_FALSE(read.error().reason.empty());
}

TEST(ReadFile, RefusesADirectory)
{
    const auto read = read_file(std::filesystem::path{::testing::TempDir()});
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error().reason, "not a regular file");
}
