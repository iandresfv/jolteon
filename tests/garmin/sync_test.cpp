#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/garmin/http.h"
#include "jolteon/garmin/personal_api.h"
#include "jolteon/garmin/sync.h"
#include "jolteon/library/activity_library.h"
#include "jolteon/library/read_file.h"

#include "garmin/fake_http_client.h"
#include "garmin/zip_builder.h"

using jolteon::garmin::PersonalApi;
using jolteon::garmin::sync;
using jolteon::garmin::SyncOptions;
using jolteon::garmin::SyncReport;
using jolteon::library::ActivityLibrary;
using jolteon::test::bytes_of;
using jolteon::test::FakeHttpClient;
using jolteon::test::stored_zip;

namespace
{
    std::vector<std::byte> fixture_bytes()
    {
        return jolteon::library::read_file(std::filesystem::path{JOLTEON_FIXTURES_DIR} /
                                           "minimal.fit")
            .value_or(std::vector<std::byte>{});
    }

    std::vector<std::byte> activity_archive(std::int64_t id)
    {
        return stored_zip(
            {{.name = std::to_string(id) + "_ACTIVITY.fit", .bytes = fixture_bytes()}});
    }

    std::string page_of(const std::vector<std::int64_t> & ids)
    {
        std::string json{"["};
        for(const std::int64_t id : ids)
        {
            json += (json.size() > 1 ? "," : "") + std::string{R"({"activityId":)"} +
                    std::to_string(id) + "}";
        }
        return json + "]";
    }

    class SyncTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            library_folder = std::filesystem::path{::testing::TempDir()} /
                             (std::string{"jolteon_sync_"} +
                              ::testing::UnitTest::GetInstance()->current_test_info()->name());
            std::filesystem::remove_all(library_folder);
        }

        SyncReport run(std::unique_ptr<FakeHttpClient> client, const SyncOptions & options)
        {
            const FakeHttpClient * const observer = client.get();
            PersonalApi api{std::move(client), "fake-key", "https://api.test"};
            auto library = ActivityLibrary::open(library_folder);
            EXPECT_TRUE(library.has_value());
            auto report = sync(api, *library, options, [this](std::chrono::milliseconds pause)
                               { recorded_waits.push_back(pause); });
            sent_requests = observer->requests();
            unused_replies = observer->replies_left();
            return report;
        }

        [[nodiscard]] const std::vector<jolteon::garmin::HttpRequest> & requests() const
        {
            return sent_requests;
        }

        [[nodiscard]] std::size_t replies_left() const
        {
            return unused_replies;
        }

        [[nodiscard]] const std::vector<std::chrono::milliseconds> & waits() const
        {
            return recorded_waits;
        }

        [[nodiscard]] bool stored_in_library(std::int64_t activity_id) const
        {
            const auto library = ActivityLibrary::open(library_folder);
            return library.has_value() && library->contains(activity_id);
        }

    private:
        std::filesystem::path library_folder{};
        std::vector<std::chrono::milliseconds> recorded_waits{};
        std::vector<jolteon::garmin::HttpRequest> sent_requests{};
        std::size_t unused_replies{};
    };
}

TEST_F(SyncTest, DownloadsTheNewActivitiesWithAPauseBetweenThem)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token")
        .reply(200, page_of({3, 2, 1}))
        .reply(200, activity_archive(3))
        .reply(200, activity_archive(2))
        .reply(200, activity_archive(1));
    const auto report = run(std::move(client), SyncOptions{});
    EXPECT_FALSE(report.stopped_by.has_value()) << report.stopped_by.value_or("");
    ASSERT_EQ(report.stored.size(), 3U);
    EXPECT_EQ(report.stored.front().filename().string().ends_with("Z_3.fit"), true);
    EXPECT_EQ(waits(),
              (std::vector<std::chrono::milliseconds>(2, std::chrono::milliseconds{1000})));
    EXPECT_TRUE(stored_in_library(2));
}

TEST_F(SyncTest, WritesNothingTheSecondTime)
{
    auto first = std::make_unique<FakeHttpClient>();
    first->reply(200, "token")
        .reply(200, page_of({2, 1}))
        .reply(200, activity_archive(2))
        .reply(200, activity_archive(1));
    ASSERT_EQ(run(std::move(first), SyncOptions{}).stored.size(), 2U);

    auto second = std::make_unique<FakeHttpClient>();
    second->reply(200, "token").reply(200, page_of({2, 1}));
    const auto report = run(std::move(second), SyncOptions{});
    EXPECT_TRUE(report.stored.empty());
    EXPECT_EQ(report.already_present, 2U);
    EXPECT_EQ(requests().size(), 2U);
}

TEST_F(SyncTest, GoesToTheNextPageOnlyWhileItFindsSomethingNew)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token")
        .reply(200, page_of({4, 3}))
        .reply(200, activity_archive(4))
        .reply(200, activity_archive(3))
        .reply(200, page_of({2, 1}))
        .reply(200, activity_archive(2))
        .reply(200, activity_archive(1))
        .reply(200, page_of({}));
    const auto report = run(std::move(client), SyncOptions{.page_size = 2});
    EXPECT_EQ(report.stored.size(), 4U);
    EXPECT_EQ(requests().at(4).url,
              "https://api.test/activitylist-service/activities/search/activities?start=2&limit=2");
    EXPECT_EQ(replies_left(), 0U);
}

TEST_F(SyncTest, StopsAtTheLimit)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token")
        .reply(200, page_of({3, 2, 1}))
        .reply(200, activity_archive(3))
        .reply(200, activity_archive(2));
    const auto report = run(std::move(client), SyncOptions{.limit = 2});
    EXPECT_EQ(report.stored.size(), 2U);
    EXPECT_FALSE(report.stopped_by.has_value());
}

TEST_F(SyncTest, DoesNotStoreACorruptDownloadAndGoesOn)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token")
        .reply(200, page_of({2, 1}))
        .reply(200, stored_zip({{.name = "2_ACTIVITY.fit", .bytes = bytes_of("not a fit file")}}))
        .reply(200, activity_archive(1));
    const auto report = run(std::move(client), SyncOptions{});
    EXPECT_EQ(report.stored.size(), 1U);
    ASSERT_EQ(report.rejected.size(), 1U);
    EXPECT_EQ(report.rejected.front().rfind("2: ", 0), 0U);
    EXPECT_FALSE(stored_in_library(2));
}

TEST_F(SyncTest, StopsOnTooManyRequestsAndKeepsWhatItStored)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token")
        .reply(200, page_of({3, 2, 1}))
        .reply(200, activity_archive(3))
        .reply(429, "");
    const auto report = run(std::move(client), SyncOptions{});
    EXPECT_EQ(report.stored.size(), 1U);
    ASSERT_TRUE(report.stopped_by.has_value());
    EXPECT_NE(report.stopped_by.value_or("").find("(429)"), std::string::npos);
}

TEST_F(SyncTest, StopsOnARefusalOrAServerError)
{
    for(const int status : {403, 500, 503})
    {
        auto client = std::make_unique<FakeHttpClient>();
        client->reply(200, "token").reply(200, page_of({2, 1})).reply(status, "");
        const auto report = run(std::move(client), SyncOptions{});
        EXPECT_TRUE(report.stored.empty()) << status;
        EXPECT_TRUE(report.rejected.empty()) << status;
        EXPECT_NE(report.stopped_by.value_or("").find(std::format("({})", status)),
                  std::string::npos)
            << status;
    }
}

TEST_F(SyncTest, SkipsAnActivityTheServiceDoesNotHaveAndGoesOn)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token")
        .reply(200, page_of({2, 1}))
        .reply(404, "")
        .reply(200, activity_archive(1));
    const auto report = run(std::move(client), SyncOptions{});
    EXPECT_EQ(report.stored.size(), 1U);
    ASSERT_EQ(report.rejected.size(), 1U);
    EXPECT_EQ(report.rejected.front().rfind("2: ", 0), 0U);
    EXPECT_FALSE(report.stopped_by.has_value());
}
