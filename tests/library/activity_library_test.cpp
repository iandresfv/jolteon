#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/library/activity_library.h"
#include "jolteon/library/find_activities.h"
#include "jolteon/library/read_file.h"

using jolteon::library::activity_file_name;
using jolteon::library::activity_id_of;
using jolteon::library::ActivityLibrary;

namespace
{
    constexpr std::chrono::sys_seconds start{
        std::chrono::sys_days{std::chrono::year{2026} / 11 / 8} + std::chrono::hours{7} +
        std::chrono::minutes{5} + std::chrono::seconds{9}};

    std::filesystem::path fresh_folder(const std::string & name)
    {
        const auto folder = std::filesystem::path{::testing::TempDir()} / name;
        std::filesystem::remove_all(folder);
        return folder;
    }

    std::vector<std::byte> three_bytes()
    {
        return {std::byte{1}, std::byte{2}, std::byte{3}};
    }
}

TEST(ActivityFileName, PutsTheFileInItsYearWithTheStartAndTheId)
{
    EXPECT_EQ(activity_file_name(123456, start).generic_string(),
              "2026/2026-11-08T070509Z_123456.fit");
}

TEST(ActivityIdOf, ReadsTheIdFromBothNamingSchemes)
{
    EXPECT_EQ(activity_id_of("2026/2026-11-08T070509Z_123456.fit"),
              std::optional<std::int64_t>{123456});
    EXPECT_EQ(activity_id_of("manual/987_ACTIVITY.fit"), std::optional<std::int64_t>{987});
    EXPECT_EQ(activity_id_of("manual/987_ACTIVITY.FIT"), std::optional<std::int64_t>{987});
    EXPECT_FALSE(activity_id_of("notes_12.txt").has_value());
    EXPECT_FALSE(activity_id_of("morning-run.fit").has_value());
    EXPECT_FALSE(activity_id_of(".2026-11-08T070509Z_123456.fit.partial").has_value());
}

TEST(ActivityLibrary, KnowsTheActivitiesAlreadyInTheFolder)
{
    const auto folder = fresh_folder("jolteon_library_known");
    std::filesystem::create_directories(folder / "manual");
    std::ofstream{folder / "manual" / "987_ACTIVITY.fit"} << "x";
    const auto library = ActivityLibrary::open(folder);
    ASSERT_TRUE(library.has_value());
    EXPECT_TRUE(library->contains(987));
    EXPECT_FALSE(library->contains(988));
}

TEST(ActivityLibrary, StoresAFileAndThenContainsIt)
{
    const auto folder = fresh_folder("jolteon_library_store");
    auto library = ActivityLibrary::open(folder);
    ASSERT_TRUE(library.has_value());
    const auto stored = library->store(123456, start, three_bytes());
    ASSERT_TRUE(stored.has_value()) << jolteon::library::describe(stored.error());
    EXPECT_EQ(*stored, folder / "2026" / "2026-11-08T070509Z_123456.fit");
    EXPECT_TRUE(library->contains(123456));
    EXPECT_EQ(jolteon::library::read_file(*stored).value_or(std::vector<std::byte>{}),
              three_bytes());
    EXPECT_TRUE(ActivityLibrary::open(folder).value_or(*library).contains(123456));
}

TEST(ActivityLibrary, IgnoresAndReplacesAFileLeftHalfWrittenByACrash)
{
    const auto folder = fresh_folder("jolteon_library_crash");
    std::filesystem::create_directories(folder / "2026");
    const auto partial = folder / "2026" / ".2026-11-08T070509Z_123456.fit.partial";
    std::ofstream{partial} << "half";

    auto library = ActivityLibrary::open(folder);
    ASSERT_TRUE(library.has_value());
    EXPECT_FALSE(library->contains(123456));
    const auto found = jolteon::library::find_activities(folder);
    ASSERT_TRUE(found.has_value());
    EXPECT_TRUE(found->activities.empty());
    EXPECT_TRUE(found->skipped.empty());

    ASSERT_TRUE(library->store(123456, start, three_bytes()).has_value());
    EXPECT_FALSE(std::filesystem::exists(partial));
}

TEST(ActivityLibrary, LeavesNoFileBehindWhenTheRenameFails)
{
    const auto folder = fresh_folder("jolteon_library_rename");
    std::filesystem::create_directories(folder / "2026" / "2026-11-08T070509Z_123456.fit" /
                                        "occupied");
    auto library = ActivityLibrary::open(folder);
    ASSERT_TRUE(library.has_value());
    const auto stored = library->store(123456, start, three_bytes());
    ASSERT_FALSE(stored.has_value());
    EXPECT_FALSE(
        std::filesystem::exists(folder / "2026" / ".2026-11-08T070509Z_123456.fit.partial"));
    EXPECT_FALSE(library->contains(123456));
}

TEST(ActivityLibrary, RefusesAPathThatIsAFile)
{
    const auto folder = fresh_folder("jolteon_library_file");
    std::filesystem::create_directories(folder);
    std::ofstream{folder / "plain"} << "x";
    EXPECT_FALSE(ActivityLibrary::open(folder / "plain").has_value());
}
