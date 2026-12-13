#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/cli/dump.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/fit/decoder.h"

#include "support/bytes.h"
#include "support/fit_builder.h"

using jolteon::cli::DumpOptions;
using jolteon::cli::print_dump;
using jolteon::test::bytes;
using jolteon::test::concat;
using jolteon::test::FitBuilder;
using jolteon::test::little;

namespace
{
    std::vector<jolteon::fit::File> sample_files()
    {
        const auto file =
            FitBuilder{}
                .definition(
                    {.local_type = 0, .global_number = 0, .fields = {{0, 1, 0x00}, {1, 2, 0x84}}})
                .data(0, concat({little(4, 1), little(1, 2)}))
                .definition({.local_type = 1,
                             .global_number = 20,
                             .fields = {{253, 4, 0x86}, {3, 1, 0x02}, {2, 2, 0x84}},
                             .developer_fields = {{7, 2, 0}}})
                .data(1, concat({little(1000, 4), little(142, 1), little(0xFFFF, 2),
                                 bytes({0xAB, 0xCD})}))
                .data(1, concat({little(1001, 4), little(143, 1), little(2600, 2),
                                 bytes({0x01, 0x02})}))
                .build();
        return jolteon::fit::decode(file).value_or(std::vector<jolteon::fit::File>{});
    }

    std::string dumped(const DumpOptions & options)
    {
        std::ostringstream out{};
        print_dump(sample_files(), options, out);
        return out.str();
    }
}

TEST(DumpCommand, PrintsTheHeaderAndEveryFieldByNumber)
{
    EXPECT_EQ(dumped({}),
              "file 1: header_size=14 protocol=2.0 profile=21.223 data_size=55 messages=3\n"
              "message 0 local=0 offset=26\n"
              "    0 enum    = 4\n"
              "    1 uint16  = 1\n"
              "message 20 local=1 offset=49\n"
              "  253 uint32  = 1000\n"
              "    3 uint8   = 142\n"
              "    2 uint16  = -\n"
              "  dev 0:7 = 0xabcd\n"
              "message 20 local=1 offset=59\n"
              "  253 uint32  = 1001\n"
              "    3 uint8   = 143\n"
              "    2 uint16  = 2600\n"
              "  dev 0:7 = 0x0102\n");
}

TEST(DumpCommand, PrintsCanonicalLinesSortedByFieldWithoutAbsentValues)
{
    EXPECT_EQ(dumped({.canonical = true}), "message 0 | 0=4 | 1=1\n"
                                           "message 20 | 3=142 | 253=1000\n"
                                           "message 20 | 2=2600 | 3=143 | 253=1001\n");
}

TEST(DumpCommand, PrintsOnlyTheRequestedMessageNumber)
{
    EXPECT_EQ(dumped({.message = 0, .canonical = true}), "message 0 | 0=4 | 1=1\n");
}

TEST(DumpCommand, StopsAtTheLimit)
{
    EXPECT_EQ(dumped({.message = 20, .limit = 1, .canonical = true}),
              "message 20 | 3=142 | 253=1000\n");
    EXPECT_EQ(dumped({.limit = 0, .canonical = true}), "");
}

TEST(DumpCommand, FailsOnAFileThatDoesNotDecode)
{
    const auto path = std::filesystem::path{::testing::TempDir()} / "jolteon_dump_missing.fit";
    std::ostringstream out{};
    std::ostringstream err{};
    EXPECT_EQ(jolteon::cli::dump(path, {}, out, err), jolteon::cli::exit_failure);
    EXPECT_EQ(out.str(), "");
    EXPECT_FALSE(err.str().empty());
}
