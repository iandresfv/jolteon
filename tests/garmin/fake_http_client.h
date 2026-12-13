#pragma once

#include <cstddef>
#include <deque>
#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "jolteon/garmin/http.h"

namespace jolteon::test
{
    inline std::vector<std::byte> bytes_of(std::string_view text)
    {
        std::vector<std::byte> bytes{};
        for(const char next : text)
        {
            bytes.push_back(static_cast<std::byte>(next));
        }
        return bytes;
    }

    class FakeHttpClient final : public garmin::HttpClient
    {
    public:
        FakeHttpClient & reply(int status, std::vector<std::byte> body)
        {
            replies.emplace_back(garmin::HttpResponse{.status = status, .body = std::move(body)});
            return *this;
        }

        FakeHttpClient & reply(int status, std::string_view body)
        {
            return reply(status, bytes_of(body));
        }

        FakeHttpClient & fail(std::string reason)
        {
            replies.emplace_back(
                std::unexpected{garmin::HttpError{.url = "", .reason = std::move(reason)}});
            return *this;
        }

        [[nodiscard]] std::expected<garmin::HttpResponse, garmin::HttpError>
        send(const garmin::HttpRequest & request) override
        {
            sent.push_back(request);
            if(replies.empty())
            {
                return std::unexpected{
                    garmin::HttpError{.url = request.url, .reason = "no scripted reply"}};
            }
            auto next = std::move(replies.front());
            replies.pop_front();
            if(!next.has_value())
            {
                next.error().url = request.url;
            }
            return next;
        }

        [[nodiscard]] const std::vector<garmin::HttpRequest> & requests() const
        {
            return sent;
        }

        [[nodiscard]] std::size_t replies_left() const
        {
            return replies.size();
        }

    private:
        std::deque<std::expected<garmin::HttpResponse, garmin::HttpError>> replies{};
        std::vector<garmin::HttpRequest> sent{};
    };

    inline std::string header_value(const garmin::HttpRequest & request, std::string_view name)
    {
        for(const garmin::HttpHeader & header : request.headers)
        {
            if(header.name == name)
            {
                return header.value;
            }
        }
        return {};
    }
}
