#pragma once

#include <chrono>
#include <cstddef>
#include <expected>

#include "jolteon/garmin/http.h"

namespace jolteon::garmin
{
    inline constexpr std::chrono::seconds default_timeout{30};
    inline constexpr std::size_t default_max_body_bytes{64UZ * 1024UZ * 1024UZ};

    struct CurlOptions
    {
        std::chrono::seconds timeout{default_timeout};
        std::size_t max_body_bytes{default_max_body_bytes};
        bool allow_plain_http{};
    };

    class CurlHttpClient final : public HttpClient
    {
    public:
        explicit CurlHttpClient(CurlOptions client_options);

        [[nodiscard]] std::expected<HttpResponse, HttpError>
        send(const HttpRequest & request) override;

    private:
        CurlOptions options{};
    };
}
