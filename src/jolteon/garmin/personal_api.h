#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "jolteon/garmin/http.h"

namespace jolteon::garmin
{
    inline constexpr std::string_view personal_api_url{"https://personal.connectapi.garmin.com"};

    inline constexpr int status_unauthorized{401};
    inline constexpr int status_forbidden{403};
    inline constexpr int status_too_many_requests{429};
    inline constexpr int first_server_error{500};

    struct ApiError
    {
        int status{};
        std::string path{};
        std::string reason{};

        bool operator==(const ApiError &) const = default;
    };

    [[nodiscard]] std::string describe(const ApiError & error);

    struct ListQuery
    {
        std::size_t start{};
        std::size_t limit{};
        std::optional<std::chrono::sys_days> since{};
    };

    struct ListedActivity
    {
        std::int64_t id{};

        bool operator==(const ListedActivity &) const = default;
    };

    class PersonalApi
    {
    public:
        PersonalApi(std::unique_ptr<HttpClient> client, std::string api_key,
                    std::string base_url = std::string{personal_api_url});

        [[nodiscard]] std::expected<void, ApiError> exchange_token();
        [[nodiscard]] std::expected<std::vector<ListedActivity>, ApiError>
        list_activities(const ListQuery & query);
        [[nodiscard]] std::expected<std::vector<std::byte>, ApiError>
        download(std::int64_t activity_id);

    private:
        [[nodiscard]] std::expected<HttpResponse, ApiError> authorized_get(const std::string & path,
                                                                           std::string_view accept);

        std::unique_ptr<HttpClient> http{};
        std::string key{};
        std::string base{};
        std::string token{};
        bool exchanged_again{};
    };
}
