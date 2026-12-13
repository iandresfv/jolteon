#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/garmin/http.h"
#include "jolteon/garmin/personal_api.h"

#include "garmin/fake_http_client.h"

using jolteon::garmin::ApiError;
using jolteon::garmin::HttpMethod;
using jolteon::garmin::ListedActivity;
using jolteon::garmin::ListQuery;
using jolteon::garmin::PersonalApi;
using jolteon::test::bytes_of;
using jolteon::test::FakeHttpClient;
using jolteon::test::header_value;

namespace
{
    constexpr std::string_view fake_key{"fake-key-not-a-secret"};
    constexpr std::string_view base{"https://api.test"};

    PersonalApi api_over(std::unique_ptr<FakeHttpClient> client)
    {
        return PersonalApi{std::move(client), std::string{fake_key}, std::string{base}};
    }
}

TEST(PersonalApi, ExchangesTheKeyForATokenAndListsActivities)
{
    auto client = std::make_unique<FakeHttpClient>();
    const FakeHttpClient & http = *client;
    client->reply(200, "token-1\n")
        .reply(200, R"([{"activityId": 101, "activityName": "Run"}, {"activityId": 102}])");
    auto api = api_over(std::move(client));

    const auto listed = api.list_activities(ListQuery{.start = 0, .limit = 20});
    ASSERT_TRUE(listed.has_value()) << jolteon::garmin::describe(listed.error());
    EXPECT_EQ(*listed, (std::vector<ListedActivity>{{.id = 101}, {.id = 102}}));

    ASSERT_EQ(http.requests().size(), 2U);
    const auto & exchange = http.requests().at(0);
    EXPECT_EQ(exchange.method, HttpMethod::post);
    EXPECT_EQ(exchange.url,
              "https://api.test/personalapitoken-service/personal-api/personal-api-key/token");
    EXPECT_EQ(header_value(exchange, "Authorization"), "ApiKey fake-key-not-a-secret");
    const auto & list = http.requests().at(1);
    EXPECT_EQ(list.method, HttpMethod::get);
    EXPECT_EQ(
        list.url,
        "https://api.test/activitylist-service/activities/search/activities?start=0&limit=20");
    EXPECT_EQ(header_value(list, "Authorization"), "Bearer token-1");
    EXPECT_EQ(header_value(list, "Accept"), "application/json");
}

TEST(PersonalApi, AsksForActivitiesSinceADate)
{
    auto client = std::make_unique<FakeHttpClient>();
    const FakeHttpClient & http = *client;
    client->reply(200, "token").reply(200, "[]");
    auto api = api_over(std::move(client));
    const std::chrono::sys_days since{std::chrono::year{2026} / std::chrono::November / 1};
    ASSERT_TRUE(
        api.list_activities(ListQuery{.start = 40, .limit = 20, .since = since}).has_value());
    EXPECT_EQ(http.requests().at(1).url, "https://api.test/activitylist-service/activities/search/"
                                         "activities?start=40&limit=20&startDate=2026-11-01");
}

TEST(PersonalApi, DownloadsTheArchiveOfAnActivity)
{
    auto client = std::make_unique<FakeHttpClient>();
    const FakeHttpClient & http = *client;
    client->reply(200, "token").reply(200, bytes_of("PK\x03\x04"));
    auto api = api_over(std::move(client));
    const auto archive = api.download(987);
    ASSERT_TRUE(archive.has_value());
    EXPECT_EQ(*archive, bytes_of("PK\x03\x04"));
    EXPECT_EQ(http.requests().at(1).url, "https://api.test/download-service/files/activity/987");
}

TEST(PersonalApi, ExchangesTheKeyAgainOnceWhenTheTokenIsRefused)
{
    auto client = std::make_unique<FakeHttpClient>();
    const FakeHttpClient & http = *client;
    client->reply(200, "old").reply(401, "").reply(200, "new").reply(200, "[]").reply(401, "");
    auto api = api_over(std::move(client));

    ASSERT_TRUE(api.list_activities(ListQuery{.limit = 20}).has_value());
    EXPECT_EQ(header_value(http.requests().at(3), "Authorization"), "Bearer new");

    const auto refused = api.download(1);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), (ApiError{.status = 401,
                                         .path = "/download-service/files/activity/1",
                                         .reason = "the key or token was refused"}));
    EXPECT_EQ(http.replies_left(), 0U);
}

TEST(PersonalApi, ReportsTooManyRequestsWithItsStatus)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token").reply(429, "slow down");
    auto api = api_over(std::move(client));
    const auto listed = api.list_activities(ListQuery{.limit = 20});
    ASSERT_FALSE(listed.has_value());
    EXPECT_EQ(listed.error().status, 429);
    EXPECT_EQ(jolteon::garmin::describe(listed.error()),
              "/activitylist-service/activities/search/activities?start=0&limit=20: too many "
              "requests; try later (429)");
}

TEST(PersonalApi, RefusesAListThatIsNotWhatItExpects)
{
    for(const std::string_view body :
        {"not json", R"({"activityId": 1})", R"([{"name": "no id"}])"})
    {
        auto client = std::make_unique<FakeHttpClient>();
        client->reply(200, "token").reply(200, body);
        auto api = api_over(std::move(client));
        EXPECT_FALSE(api.list_activities(ListQuery{.limit = 20}).has_value()) << body;
    }
}

TEST(PersonalApi, NeverPutsTheKeyOrTheTokenInAnError)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "secret-token").fail("connection reset").reply(500, "");
    auto api = api_over(std::move(client));
    std::vector<std::string> messages{};
    const auto listed = api.list_activities(ListQuery{.limit = 20});
    ASSERT_FALSE(listed.has_value());
    messages.push_back(jolteon::garmin::describe(listed.error()));
    const auto downloaded = api.download(5);
    ASSERT_FALSE(downloaded.has_value());
    messages.push_back(jolteon::garmin::describe(downloaded.error()));
    for(const std::string & message : messages)
    {
        EXPECT_EQ(message.find(fake_key), std::string::npos) << message;
        EXPECT_EQ(message.find("secret-token"), std::string::npos) << message;
    }
}

TEST(PersonalApi, ReportsARefusedKey)
{
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(401, "");
    auto api = api_over(std::move(client));
    const auto exchanged = api.exchange_token();
    ASSERT_FALSE(exchanged.has_value());
    EXPECT_EQ(exchanged.error().status, 401);
}
