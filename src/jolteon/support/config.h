#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace jolteon::support
{
    struct ConfigError
    {
        std::size_t line{};
        std::string message{};

        bool operator==(const ConfigError &) const = default;
    };

    [[nodiscard]] std::string describe(const ConfigError & error);

    struct ConfigEntry
    {
        std::string key{};
        std::string value{};
        std::size_t line{};
    };

    class Config
    {
    public:
        [[nodiscard]] static std::expected<Config, ConfigError> parse(std::string_view text);

        [[nodiscard]] std::optional<ConfigEntry> entry(std::string_view key) const;
        [[nodiscard]] std::expected<std::optional<std::int64_t>, ConfigError>
        integer(std::string_view key) const;
        [[nodiscard]] std::optional<ConfigError>
        unknown_key(std::span<const std::string_view> known) const;

    private:
        std::vector<ConfigEntry> entries{};
    };

    [[nodiscard]] std::string_view trim(std::string_view text);
    [[nodiscard]] std::expected<std::int64_t, std::string> parse_integer(std::string_view text);
}
