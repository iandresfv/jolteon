#include <cstddef>
#include <string>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/garmin/curl_http_client.h"
#include "jolteon/garmin/http.h"

#include "garmin/loopback_server.h"

using jolteon::garmin::CurlHttpClient;
using jolteon::garmin::CurlOptions;
using jolteon::garmin::HttpClient;
using jolteon::garmin::HttpMethod;
using jolteon::garmin::HttpRequest;
using jolteon::test::LoopbackServer;

static_assert(std::is_abstract_v<HttpClient>);

namespace
{
    std::string text_of(const std::vector<std::byte> & bytes)
    {
        std::string text{};
        for(const std::byte next : bytes)
        {
            text.push_back(static_cast<char>(next));
        }
        return text;
    }

    std::string local_url(const LoopbackServer & server, const std::string & path)
    {
        return "http://127.0.0.1:" + std::to_string(server.port()) + path;
    }

    CurlHttpClient plain_http_client()
    {
        return CurlHttpClient{CurlOptions{.allow_plain_http = true}};
    }
}

TEST(CurlHttpClient, SendsTheHeadersAndReturnsStatusAndBody)
{
    LoopbackServer server{"HTTP/1.1 200 OK\r\nContent-Length: 5\r\nConnection: close\r\n\r\nhello"};
    auto client = plain_http_client();
    const auto response =
        client.send(HttpRequest{.method = HttpMethod::get,
                                .url = local_url(server, "/list?start=0"),
                                .headers = {{.name = "Accept", .value = "application/json"}}});
    ASSERT_TRUE(response.has_value()) << jolteon::garmin::describe(response.error());
    EXPECT_EQ(response->status, 200);
    EXPECT_EQ(text_of(response->body), "hello");
    const std::string request = server.received_request();
    EXPECT_EQ(request.rfind("GET /list?start=0 HTTP/1.1\r\n", 0), 0U);
    EXPECT_NE(request.find("\r\nAccept: application/json\r\n"), std::string::npos);
}

TEST(CurlHttpClient, PostsWithAnEmptyBody)
{
    LoopbackServer server{"HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\nok"};
    auto client = plain_http_client();
    const auto response =
        client.send(HttpRequest{.method = HttpMethod::post, .url = local_url(server, "/token")});
    ASSERT_TRUE(response.has_value()) << jolteon::garmin::describe(response.error());
    const std::string request = server.received_request();
    EXPECT_EQ(request.rfind("POST /token HTTP/1.1\r\n", 0), 0U);
    EXPECT_NE(request.find("\r\nContent-Length: 0\r\n"), std::string::npos);
}

TEST(CurlHttpClient, ReturnsAnErrorStatusAsAResponse)
{
    const LoopbackServer server{
        "HTTP/1.1 401 Unauthorized\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"};
    auto client = plain_http_client();
    const auto response = client.send(HttpRequest{.url = local_url(server, "/list")});
    ASSERT_TRUE(response.has_value()) << jolteon::garmin::describe(response.error());
    EXPECT_EQ(response->status, 401);
    EXPECT_TRUE(response->body.empty());
}

TEST(CurlHttpClient, RefusesABodyLargerThanItsLimit)
{
    LoopbackServer server{"HTTP/1.1 200 OK\r\nContent-Length: 5\r\nConnection: close\r\n\r\nhello"};
    CurlHttpClient client{CurlOptions{.max_body_bytes = 3, .allow_plain_http = true}};
    const auto response = client.send(HttpRequest{.url = local_url(server, "/download")});
    ASSERT_FALSE(response.has_value());
    EXPECT_EQ(response.error().reason, "the response is larger than 3 bytes");
    static_cast<void>(server.received_request());
}

TEST(CurlHttpClient, RefusesPlainHttpUnlessAllowed)
{
    CurlHttpClient client{CurlOptions{}};
    const auto response = client.send(HttpRequest{.url = "http://127.0.0.1:9/list"});
    ASSERT_FALSE(response.has_value());
    EXPECT_EQ(response.error().url, "http://127.0.0.1:9/list");
}
