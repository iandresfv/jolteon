#include "jolteon/garmin/personal_api.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "jolteon/garmin/http.h"

namespace jolteon::garmin
{
    namespace
    {
        constexpr std::string_view token_path{
            "/personalapitoken-service/personal-api/personal-api-key/token"};
        constexpr std::string_view list_path{"/activitylist-service/activities/search/activities"};
        constexpr std::string_view download_path{"/download-service/files/activity/"};
        constexpr std::string_view json_type{"application/json"};
        constexpr std::string_view zip_types{
            "application/zip, application/x-zip-compressed, application/octet-stream"};
        constexpr int first_success{200};
        constexpr int first_redirect{300};
        constexpr std::string_view blanks{" \t\r\n"};

        bool succeeded(const HttpResponse & response)
        {
            return response.status >= first_success && response.status < first_redirect;
        }

        std::string text_of(const std::vector<std::byte> & bytes)
        {
            std::string text(bytes.size(), '\0');
            std::ranges::transform(bytes, text.begin(),
                                   [](std::byte next) { return static_cast<char>(next); });
            return text;
        }

        std::string trimmed(std::string_view text)
        {
            const auto first = text.find_first_not_of(blanks);
            if(first == std::string_view::npos)
            {
                return {};
            }
            return std::string{text.substr(first, text.find_last_not_of(blanks) - first + 1)};
        }

        ApiError refused(const std::string & path, const HttpResponse & response)
        {
            if(response.status == status_unauthorized)
            {
                return ApiError{.status = response.status,
                                .path = path,
                                .reason = "the key or token was refused"};
            }
            if(response.status == status_too_many_requests)
            {
                return ApiError{.status = response.status,
                                .path = path,
                                .reason = "too many requests; try later"};
            }
            return ApiError{.status = response.status,
                            .path = path,
                            .reason = std::format("the service answered {}", response.status)};
        }

        ApiError unreachable(const std::string & path, const HttpError & error)
        {
            return ApiError{.status = 0, .path = path, .reason = error.reason};
        }

        std::string list_query_path(const ListQuery & query)
        {
            std::string path =
                std::format("{}?start={}&limit={}", list_path, query.start, query.limit);
            if(query.since.has_value())
            {
                path += std::format("&startDate={:%F}", *query.since);
            }
            return path;
        }
    }

    std::string describe(const ApiError & error)
    {
        if(error.status == 0)
        {
            return std::format("{}: {}", error.path, error.reason);
        }
        return std::format("{}: {} ({})", error.path, error.reason, error.status);
    }

    PersonalApi::PersonalApi(std::unique_ptr<HttpClient> client, std::string api_key,
                             std::string base_url)
        : http{std::move(client)}, key{std::move(api_key)}, base{std::move(base_url)}
    {
    }

    std::expected<void, ApiError> PersonalApi::exchange_token()
    {
        const std::string path{token_path};
        const auto response =
            http->send(HttpRequest{.method = HttpMethod::post,
                                   .url = base + path,
                                   .headers = {{.name = "Authorization", .value = "ApiKey " + key},
                                               {.name = "Accept", .value = "*/*"}}});
        if(!response.has_value())
        {
            return std::unexpected{unreachable(path, response.error())};
        }
        if(!succeeded(*response))
        {
            return std::unexpected{refused(path, *response)};
        }
        std::string received = trimmed(text_of(response->body));
        if(received.empty())
        {
            return std::unexpected{
                ApiError{.status = response->status, .path = path, .reason = "the token is empty"}};
        }
        token = std::move(received);
        return {};
    }

    std::expected<HttpResponse, ApiError> PersonalApi::authorized_get(const std::string & path,
                                                                      std::string_view accept)
    {
        if(token.empty())
        {
            if(auto exchanged = exchange_token(); !exchanged.has_value())
            {
                return std::unexpected{exchanged.error()};
            }
        }
        for(;;)
        {
            auto response = http->send(
                HttpRequest{.method = HttpMethod::get,
                            .url = base + path,
                            .headers = {{.name = "Authorization", .value = "Bearer " + token},
                                        {.name = "Accept", .value = std::string{accept}}}});
            if(!response.has_value())
            {
                return std::unexpected{unreachable(path, response.error())};
            }
            if(response->status == status_unauthorized && !exchanged_again)
            {
                exchanged_again = true;
                if(auto exchanged = exchange_token(); !exchanged.has_value())
                {
                    return std::unexpected{exchanged.error()};
                }
                continue;
            }
            if(!succeeded(*response))
            {
                return std::unexpected{refused(path, *response)};
            }
            return std::move(*response);
        }
    }

    std::expected<std::vector<ListedActivity>, ApiError>
    PersonalApi::list_activities(const ListQuery & query)
    {
        const std::string path = list_query_path(query);
        const auto response = authorized_get(path, json_type);
        if(!response.has_value())
        {
            return std::unexpected{response.error()};
        }
        const auto parsed = nlohmann::json::parse(text_of(response->body), nullptr, false);
        if(parsed.is_discarded() || !parsed.is_array())
        {
            return std::unexpected{ApiError{.status = response->status,
                                            .path = path,
                                            .reason = "the activity list is not a JSON array"}};
        }
        std::vector<ListedActivity> listed{};
        for(const auto & entry : parsed)
        {
            const auto found = entry.find("activityId");
            if(found == entry.end() || !found->is_number_integer())
            {
                return std::unexpected{
                    ApiError{.status = response->status,
                             .path = path,
                             .reason = "an activity in the list has no activityId"}};
            }
            listed.push_back(ListedActivity{.id = found->get<std::int64_t>()});
        }
        return listed;
    }

    std::expected<std::vector<std::byte>, ApiError> PersonalApi::download(std::int64_t activity_id)
    {
        auto response = authorized_get(std::format("{}{}", download_path, activity_id), zip_types);
        if(!response.has_value())
        {
            return std::unexpected{response.error()};
        }
        return std::move(response->body);
    }
}
