#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace jolteon::test
{
    class Socket
    {
    public:
        explicit Socket(int descriptor) : fd{descriptor} {}
        ~Socket()
        {
            if(fd >= 0)
            {
                ::close(fd);
            }
        }
        Socket(const Socket &) = delete;
        Socket & operator=(const Socket &) = delete;
        Socket(Socket && other) noexcept : fd{std::exchange(other.fd, -1)} {}
        Socket & operator=(Socket && other) noexcept
        {
            std::swap(fd, other.fd);
            return *this;
        }

        [[nodiscard]] int get() const
        {
            return fd;
        }

    private:
        int fd{-1};
    };

    class LoopbackServer
    {
    public:
        explicit LoopbackServer(std::string canned_response)
            : listener{::socket(AF_INET, SOCK_STREAM, 0)}, response{std::move(canned_response)}
        {
            sockaddr_in address{};
            address.sin_family = AF_INET;
            address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            socklen_t length{sizeof address};
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
            auto * const generic = reinterpret_cast<sockaddr *>(&address);
            if(listener.get() < 0 || ::bind(listener.get(), generic, length) != 0 ||
               ::listen(listener.get(), 1) != 0 ||
               ::getsockname(listener.get(), generic, &length) != 0)
            {
                return;
            }
            bound_port = ntohs(address.sin_port);
            worker = std::jthread{[this] { serve_one(); }};
        }

        [[nodiscard]] std::uint16_t port() const
        {
            return bound_port;
        }

        [[nodiscard]] std::string received_request()
        {
            if(worker.joinable())
            {
                worker.join();
            }
            return received;
        }

    private:
        void serve_one()
        {
            const Socket client{::accept(listener.get(), nullptr, nullptr)};
            if(client.get() < 0)
            {
                return;
            }
            std::array<char, 4096> buffer{};
            while(received.find("\r\n\r\n") == std::string::npos)
            {
                const auto count = ::recv(client.get(), buffer.data(), buffer.size(), 0);
                if(count <= 0)
                {
                    return;
                }
                received.append(buffer.data(), static_cast<std::size_t>(count));
            }
            std::string_view rest{response};
            while(!rest.empty())
            {
                const auto sent = ::send(client.get(), rest.data(), rest.size(), MSG_NOSIGNAL);
                if(sent <= 0)
                {
                    return;
                }
                rest.remove_prefix(static_cast<std::size_t>(sent));
            }
        }

        Socket listener;
        std::string response{};
        std::string received{};
        std::uint16_t bound_port{};
        std::jthread worker{};
    };
}
