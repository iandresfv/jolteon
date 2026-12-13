#include <chrono>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/cli/exit_code.h"
#include "jolteon/cli/sync.h"
#include "jolteon/library/read_file.h"

#include "cli/scratch_file.h"
#include "garmin/fake_http_client.h"
#include "garmin/zip_builder.h"

using jolteon::cli::resolve_api_key;
using jolteon::cli::SyncCommandOptions;
using jolteon::test::FakeHttpClient;
using jolteon::test::write_text;

namespace
{
    constexpr std::string_view fake_key{"fake-key-not-a-secret"};

    struct Captured
    {
        int status{};
        std::string out{};
        std::string err{};
    };

    Captured run_sync(const SyncCommandOptions & options, std::unique_ptr<FakeHttpClient> client)
    {
        std::ostringstream out{};
        std::ostringstream err{};
        const int status = jolteon::cli::sync(
            options, std::string{fake_key}, std::move(client), [](std::chrono::milliseconds) {},
            out, err);
        return Captured{.status = status, .out = out.str(), .err = err.str()};
    }

    std::filesystem::path fresh_library(const std::string & name)
    {
        const auto folder = std::filesystem::path{::testing::TempDir()} / name;
        std::filesystem::remove_all(folder);
        return folder;
    }

    std::vector<std::byte> minimal_archive()
    {
        const auto fit = jolteon::library::read_file(std::filesystem::path{JOLTEON_FIXTURES_DIR} /
                                                     "minimal.fit");
        return jolteon::test::stored_zip(
            {{.name = "41_ACTIVITY.fit", .bytes = fit.value_or(std::vector<std::byte>{})}});
    }
}

TEST(ResolveApiKey, TakesTheKeyFromTheEnvironment)
{
    EXPECT_EQ(resolve_api_key(std::nullopt, "  from-environment\n"), "from-environment");
    const auto missing = resolve_api_key(std::nullopt, nullptr);
    ASSERT_FALSE(missing.has_value());
    EXPECT_EQ(missing.error(), "no API key: set GARMIN_PERSONAL_API_KEY or pass --key-file");
}

TEST(ResolveApiKey, PrefersTheKeyFileInEitherForm)
{
    const auto plain = write_text("jolteon_key_plain", "from-file\n");
    EXPECT_EQ(resolve_api_key(plain.string(), "from-environment"), "from-file");
    const auto dotenv = write_text("jolteon_key_dotenv",
                                   "# local\nOTHER=1\nGARMIN_PERSONAL_API_KEY=\"quoted-key\"\n");
    EXPECT_EQ(resolve_api_key(dotenv.string(), nullptr), "quoted-key");
}

TEST(ResolveApiKey, NamesTheFileButNeverItsContent)
{
    const auto empty = write_text("jolteon_key_empty", "OTHER=secret-looking-value\n");
    const auto key = resolve_api_key(empty.string(), nullptr);
    ASSERT_FALSE(key.has_value());
    EXPECT_EQ(key.error(), empty.string() + ": holds no API key");
}

TEST(SyncCommand, PrintsWhatItStoredAndASummary)
{
    const auto folder = fresh_library("jolteon_sync_command");
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(200, "token").reply(200, R"([{"activityId": 41}])").reply(200, minimal_archive());
    const auto result =
        run_sync(SyncCommandOptions{.directory = folder.string()}, std::move(client));
    EXPECT_EQ(result.status, jolteon::cli::exit_success) << result.err;
    EXPECT_EQ(result.out.rfind("stored " + folder.string() + "/", 0), 0U);
    EXPECT_NE(result.out.find("_41.fit\n1 new, 0 already present, 0 rejected\n"),
              std::string::npos);
    EXPECT_EQ(result.out.find(fake_key), std::string::npos);
    EXPECT_EQ(result.err.find(fake_key), std::string::npos);
}

TEST(SyncCommand, FailsWhenTheServiceStopsTheRun)
{
    const auto folder = fresh_library("jolteon_sync_command_stopped");
    auto client = std::make_unique<FakeHttpClient>();
    client->reply(401, "");
    const auto result =
        run_sync(SyncCommandOptions{.directory = folder.string()}, std::move(client));
    EXPECT_EQ(result.status, jolteon::cli::exit_failure);
    EXPECT_EQ(result.out, "0 new, 0 already present, 0 rejected\n");
    EXPECT_EQ(result.err,
              "stopped: /personalapitoken-service/personal-api/personal-api-key/token: the key or "
              "token was refused (401)\n");
}

TEST(SyncCommand, RefusesADateItCannotRead)
{
    auto client = std::make_unique<FakeHttpClient>();
    const auto result = run_sync(SyncCommandOptions{.since = "2026-13-01"}, std::move(client));
    EXPECT_EQ(result.status, jolteon::cli::exit_usage);
    EXPECT_EQ(result.err, "--since: expected a date like 2026-11-01, not 2026-13-01\n");
}

TEST(SyncCommand, RefusesALimitOfZero)
{
    auto client = std::make_unique<FakeHttpClient>();
    const auto result = run_sync(SyncCommandOptions{.limit = 0}, std::move(client));
    EXPECT_EQ(result.status, jolteon::cli::exit_usage);
    EXPECT_EQ(result.err, "--limit: must be at least 1\n");
}
