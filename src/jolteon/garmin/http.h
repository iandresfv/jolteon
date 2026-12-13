#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <vector>

namespace jolteon::garmin
{
    enum class HttpMethod : std::uint8_t
    {
        get,
        post,
    };

    struct HttpHeader
    {
        std::string name{};
        std::string value{};
    };

    struct HttpRequest
    {
        HttpMethod method{HttpMethod::get};
        std::string url{};
        std::vector<HttpHeader> headers{};
    };

    struct HttpResponse
    {
        int status{};
        std::vector<std::byte> body{};
    };

    struct HttpError
    {
        std::string url{};
        std::string reason{};

        bool operator==(const HttpError &) const = default;
    };

    [[nodiscard]] std::string describe(const HttpError & error);

    class HttpClient
    {
    public:
        virtual ~HttpClient() = default;
        HttpClient(const HttpClient &) = delete;
        HttpClient & operator=(const HttpClient &) = delete;
        HttpClient(HttpClient &&) = delete;
        HttpClient & operator=(HttpClient &&) = delete;

        [[nodiscard]] virtual std::expected<HttpResponse, HttpError>
        send(const HttpRequest & request) = 0;

    protected:
        HttpClient() = default;
    };
}
