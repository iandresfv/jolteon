#include "jolteon/garmin/curl_http_client.h"

#include <array>
#include <cstddef>
#include <expected>
#include <format>
#include <memory>
#include <new>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <curl/curl.h>
#include <curl/easy.h>

#include "jolteon/garmin/http.h"

namespace jolteon::garmin
{
    namespace
    {
        struct EasyHandleDeleter
        {
            void operator()(CURL * handle) const noexcept
            {
                curl_easy_cleanup(handle);
            }
        };

        struct HeaderListDeleter
        {
            void operator()(curl_slist * list) const noexcept
            {
                curl_slist_free_all(list);
            }
        };

        constexpr long max_redirects{5};

        using EasyHandle = std::unique_ptr<CURL, EasyHandleDeleter>;
        using HeaderList = std::unique_ptr<curl_slist, HeaderListDeleter>;

        class CurlLibrary
        {
        public:
            CurlLibrary() : status{curl_global_init(CURL_GLOBAL_DEFAULT)} {}
            ~CurlLibrary()
            {
                if(status == CURLE_OK)
                {
                    curl_global_cleanup();
                }
            }
            CurlLibrary(const CurlLibrary &) = delete;
            CurlLibrary & operator=(const CurlLibrary &) = delete;
            CurlLibrary(CurlLibrary &&) = delete;
            CurlLibrary & operator=(CurlLibrary &&) = delete;

            [[nodiscard]] bool ready() const
            {
                return status == CURLE_OK;
            }

        private:
            CURLcode status{CURLE_FAILED_INIT};
        };

        const CurlLibrary & curl_library()
        {
            static const CurlLibrary library{};
            return library;
        }

        struct Body
        {
            std::vector<std::byte> bytes{};
            std::size_t limit{};
            bool too_large{};
        };

        std::size_t collect_body(char * data, std::size_t size, std::size_t count,
                                 void * target) noexcept
        {
            auto & body = *static_cast<Body *>(target);
            const std::size_t length = size * count;
            if(length > body.limit - body.bytes.size())
            {
                body.too_large = true;
                return 0;
            }
            try
            {
                const std::span<const char> chunk{data, length};
                for(const char next : chunk)
                {
                    body.bytes.push_back(static_cast<std::byte>(next));
                }
            }
            catch(const std::bad_alloc &)
            {
                return 0;
            }
            return length;
        }

        template <typename T> bool set_option(CURL * handle, CURLoption option, T value)
        {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
            const CURLcode result = curl_easy_setopt(handle, option, value);
            return result == CURLE_OK;
        }

        long response_status(CURL * handle)
        {
            long status{};
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
            const CURLcode result = curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
            if(result != CURLE_OK)
            {
                return 0;
            }
            return status;
        }

        std::expected<HeaderList, std::string> header_list(const std::vector<HttpHeader> & headers)
        {
            HeaderList list{};
            for(const HttpHeader & header : headers)
            {
                const std::string line = std::format("{}: {}", header.name, header.value);
                curl_slist * const grown = curl_slist_append(list.get(), line.c_str());
                if(grown == nullptr)
                {
                    return std::unexpected{std::string{"cannot build the request headers"}};
                }
                if(list == nullptr)
                {
                    list.reset(grown);
                }
            }
            return list;
        }
    }

    CurlHttpClient::CurlHttpClient(CurlOptions client_options) : options{client_options} {}

    std::expected<HttpResponse, HttpError> CurlHttpClient::send(const HttpRequest & request)
    {
        const auto failure = [&request](std::string reason)
        { return std::unexpected{HttpError{.url = request.url, .reason = std::move(reason)}}; };

        if(!curl_library().ready())
        {
            return failure("the HTTP library could not start");
        }
        const EasyHandle handle{curl_easy_init()};
        if(handle == nullptr)
        {
            return failure("the HTTP library could not start a transfer");
        }
        auto headers = header_list(request.headers);
        if(!headers.has_value())
        {
            return failure(headers.error());
        }

        Body body{.bytes = {}, .limit = options.max_body_bytes, .too_large = false};
        std::array<char, CURL_ERROR_SIZE> message{};
        const char * const protocols = options.allow_plain_http ? "http,https" : "https";
        bool ready =
            set_option(handle.get(), CURLOPT_URL, request.url.c_str()) &&
            set_option(handle.get(), CURLOPT_HTTPHEADER, headers->get()) &&
            set_option(handle.get(), CURLOPT_WRITEFUNCTION, &collect_body) &&
            set_option(handle.get(), CURLOPT_WRITEDATA, static_cast<void *>(&body)) &&
            set_option(handle.get(), CURLOPT_ERRORBUFFER, message.data()) &&
            set_option(handle.get(), CURLOPT_TIMEOUT, static_cast<long>(options.timeout.count())) &&
            set_option(handle.get(), CURLOPT_NOSIGNAL, 1L) &&
            set_option(handle.get(), CURLOPT_FOLLOWLOCATION, 1L) &&
            set_option(handle.get(), CURLOPT_MAXREDIRS, max_redirects) &&
            set_option(handle.get(), CURLOPT_PROTOCOLS_STR, protocols) &&
            set_option(handle.get(), CURLOPT_REDIR_PROTOCOLS_STR, protocols);
        if(request.method == HttpMethod::post)
        {
            ready = ready && set_option(handle.get(), CURLOPT_POSTFIELDS, "") &&
                    set_option(handle.get(), CURLOPT_POSTFIELDSIZE, 0L);
        }
        if(!ready)
        {
            return failure("the HTTP library refused the request's options");
        }

        const CURLcode result = curl_easy_perform(handle.get());
        if(body.too_large)
        {
            return failure(
                std::format("the response is larger than {} bytes", options.max_body_bytes));
        }
        if(result != CURLE_OK)
        {
            const std::string detail{message.data()};
            return failure(detail.empty() ? std::string{curl_easy_strerror(result)} : detail);
        }
        return HttpResponse{.status = static_cast<int>(response_status(handle.get())),
                            .body = std::move(body.bytes)};
    }
}
