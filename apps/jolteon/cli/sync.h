#pragma once

#include <cstddef>
#include <expected>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>

#include "jolteon/garmin/http.h"
#include "jolteon/garmin/sync.h"

namespace jolteon::cli
{
    inline constexpr std::string_view api_key_variable{"GARMIN_PERSONAL_API_KEY"};
    inline constexpr std::string_view default_library_folder{"data/activities"};

    struct SyncCommandOptions
    {
        std::string directory{default_library_folder};
        std::size_t limit{garmin::default_sync_limit};
        std::optional<std::string> since{};
        bool full{};
        std::optional<std::string> key_file{};
    };

    [[nodiscard]] std::expected<std::string, std::string>
    resolve_api_key(const std::optional<std::string> & key_file, const char * from_environment);

    [[nodiscard]] int sync(const SyncCommandOptions & options, std::string api_key,
                           std::unique_ptr<garmin::HttpClient> http, const garmin::Wait & wait,
                           std::ostream & out, std::ostream & err);
}
