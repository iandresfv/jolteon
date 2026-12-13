#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/library/find_activities.h"

using jolteon::library::find_activities;

namespace
{
    std::filesystem::path fresh_folder(const std::string & name)
    {
        const auto folder = std::filesystem::path{::testing::TempDir()} / name;
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder / "watch");
        return folder;
    }

    void copy_fixture(const std::string & fixture, const std::filesystem::path & to)
    {
        std::filesystem::copy_file(std::filesystem::path{JOLTEON_FIXTURES_DIR} / fixture, to);
    }

    std::vector<std::string> names(const std::vector<std::filesystem::path> & paths,
                                   const std::filesystem::path & folder)
    {
        std::vector<std::string> relative{};
        std::ranges::transform(paths, std::back_inserter(relative),
                               [&folder](const std::filesystem::path & path)
                               { return path.lexically_relative(folder).generic_string(); });
        return relative;
    }
}

TEST(FindActivities, ReadsEveryFitFileUnderTheFolderInPathOrder)
{
    const auto folder = fresh_folder("jolteon_find_activities");
    copy_fixture("minimal.fit", folder / "watch" / "run.FIT");
    std::filesystem::copy_file(std::filesystem::path{JOLTEON_EXAMPLES_DIR} / "morning-run.fit",
                               folder / "morning-run.fit");
    std::ofstream{folder / "notes.txt"} << "not an activity";

    const auto discovery = find_activities(folder);
    ASSERT_TRUE(discovery.has_value());
    std::vector<std::filesystem::path> found{};
    std::ranges::transform(discovery->activities, std::back_inserter(found),
                           [](const auto & activity) { return activity.path; });
    EXPECT_EQ(names(found, folder), (std::vector<std::string>{"morning-run.fit", "watch/run.FIT"}));
    EXPECT_TRUE(discovery->skipped.empty());
}

TEST(FindActivities, SkipsTheSameActivityFoundTwice)
{
    const auto folder = fresh_folder("jolteon_find_duplicates");
    copy_fixture("minimal.fit", folder / "exported.fit");
    copy_fixture("minimal.fit", folder / "watch" / "synced.fit");

    const auto discovery = find_activities(folder);
    ASSERT_TRUE(discovery.has_value());
    ASSERT_EQ(discovery->activities.size(), 1U);
    ASSERT_EQ(discovery->skipped.size(), 1U);
    EXPECT_EQ(discovery->skipped.front().message, (folder / "watch" / "synced.fit").string() +
                                                      ": the same activity as " +
                                                      (folder / "exported.fit").string());
}

TEST(FindActivities, ReportsAFileThatCannotBeReadAndGoesOn)
{
    const auto folder = fresh_folder("jolteon_find_broken");
    std::ofstream{folder / "broken.fit"} << std::string(20, '\0');
    copy_fixture("minimal.fit", folder / "watch" / "run.fit");

    const auto discovery = find_activities(folder);
    ASSERT_TRUE(discovery.has_value());
    EXPECT_EQ(discovery->activities.size(), 1U);
    ASSERT_EQ(discovery->skipped.size(), 1U);
    EXPECT_EQ(
        discovery->skipped.front().message.rfind((folder / "broken.fit").string() + ": not_fit", 0),
        0U);
}

TEST(FindActivities, RefusesAPathThatIsNotAFolder)
{
    const auto folder = std::filesystem::path{::testing::TempDir()} / "jolteon_find_missing";
    std::filesystem::remove_all(folder);
    const auto discovery = find_activities(folder);
    ASSERT_FALSE(discovery.has_value());
    EXPECT_EQ(discovery.error().path, folder.string());
}
