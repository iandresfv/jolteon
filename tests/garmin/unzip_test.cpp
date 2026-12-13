#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/garmin/unzip.h"

#include "garmin/fake_http_client.h"
#include "garmin/zip_builder.h"

using jolteon::garmin::unzip;
using jolteon::garmin::ZipEntry;
using jolteon::test::bytes_of;
using jolteon::test::stored_zip;

TEST(Unzip, ExtractsEveryFileAndSkipsFolders)
{
    const auto archive =
        stored_zip({{.name = "activity/", .bytes = {}},
                    {.name = "activity/123_ACTIVITY.fit", .bytes = bytes_of("fit bytes")},
                    {.name = "notes.txt", .bytes = bytes_of("")}});
    const auto entries = unzip(archive);
    ASSERT_TRUE(entries.has_value()) << entries.error().reason;
    EXPECT_EQ(*entries, (std::vector<ZipEntry>{
                            {.name = "activity/123_ACTIVITY.fit", .bytes = bytes_of("fit bytes")},
                            {.name = "notes.txt", .bytes = {}}}));
}

TEST(Unzip, RefusesAnArchiveThatHoldsMoreThanTheLimit)
{
    const auto archive = stored_zip({{.name = "a.fit", .bytes = bytes_of("12345")},
                                     {.name = "b.fit", .bytes = bytes_of("67890")}});
    EXPECT_TRUE(unzip(archive, 10).has_value());
    const auto entries = unzip(archive, 9);
    ASSERT_FALSE(entries.has_value());
    EXPECT_EQ(entries.error().reason, "b.fit: the archive holds more than 9 bytes");
}

TEST(Unzip, RefusesBytesThatAreNotAnArchive)
{
    const auto entries = unzip(bytes_of("this is not a zip archive at all"));
    ASSERT_FALSE(entries.has_value());
    EXPECT_EQ(entries.error().reason.rfind("not a valid archive: ", 0), 0U);
}

TEST(Unzip, RefusesAnEntryWhoseChecksumDoesNotMatch)
{
    auto archive = stored_zip({{.name = "a.fit", .bytes = bytes_of("12345")}});
    constexpr std::size_t first_data_byte{30 + 5};
    archive.at(first_data_byte) = std::byte{'X'};
    const auto entries = unzip(archive);
    ASSERT_FALSE(entries.has_value());
    EXPECT_EQ(entries.error().reason.rfind("a.fit: ", 0), 0U);
}
