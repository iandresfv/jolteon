#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/cli/check.h"
#include "jolteon/cli/exit_code.h"

#include "support/fit_builder.h"

using jolteon::cli::check;
using jolteon::test::FitBuilder;
using jolteon::test::little;

namespace
{
    std::filesystem::path write_scratch(const std::string & name,
                                        const std::vector<std::byte> & bytes)
    {
        const auto path = std::filesystem::path{::testing::TempDir()} / name;
        std::ofstream output{path, std::ios::binary};
        for(const std::byte next : bytes)
        {
            output.put(static_cast<char>(next));
        }
        return path;
    }

    std::vector<std::byte> one_message_file()
    {
        return FitBuilder{}
            .definition({.local_type = 0, .global_number = 20, .fields = {{3, 1, 0x02}}})
            .data(0, little(142, 1))
            .build();
    }
}

TEST(CheckCommand, ReportsAValidFile)
{
    const auto path = write_scratch("jolteon_check_valid.fit", one_message_file());
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(check({path}, out, err), jolteon::cli::exit_success);
    EXPECT_EQ(out.str(), path.string() + ": valid, 1 file, 1 message\n");
    EXPECT_EQ(err.str(), "");
}

TEST(CheckCommand, ReportsACorruptFileWithItsOffsetAndFails)
{
    auto bytes = one_message_file();
    bytes.at(20) ^= std::byte{0x01};
    const auto path = write_scratch("jolteon_check_corrupt.fit", bytes);
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(check({path}, out, err), jolteon::cli::exit_failure);
    EXPECT_EQ(out.str(), "");
    EXPECT_EQ(err.str(), path.string() +
                             ": file_crc_mismatch at byte 25: the file CRC does not match the "
                             "header and data bytes\n");
}

TEST(CheckCommand, ReportsAMissingFileAndFails)
{
    const auto path = std::filesystem::path{::testing::TempDir()} / "jolteon_check_missing.fit";
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(check({path}, out, err), jolteon::cli::exit_failure);
    EXPECT_TRUE(err.str().starts_with(path.string() + ": "));
}

TEST(CheckCommand, ChecksEveryFileAndFailsIfAnyFails)
{
    const auto valid = write_scratch("jolteon_check_mixed_valid.fit", one_message_file());
    const auto truncated =
        write_scratch("jolteon_check_mixed_truncated.fit", std::vector<std::byte>(5));
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(check({truncated, valid}, out, err), jolteon::cli::exit_failure);
    EXPECT_EQ(out.str(), valid.string() + ": valid, 1 file, 1 message\n");
    EXPECT_EQ(err.str(),
              truncated.string() +
                  ": truncated_header at byte 0: the input ends inside the file header\n");
}
