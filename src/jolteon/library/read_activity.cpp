#include "jolteon/library/read_activity.h"

#include <chrono>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <format>
#include <span>
#include <string>
#include <utility>

#include "jolteon/activity/activity.h"
#include "jolteon/activity/builder.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/library/read_file.h"

namespace jolteon::library
{
    std::expected<activity::Activity, std::string>
    activity_from_bytes(std::span<const std::byte> bytes)
    {
        const auto files = fit::decode(bytes);
        if(!files.has_value())
        {
            return std::unexpected{fit::describe(files.error())};
        }
        auto built = activity::build(files->front());
        if(!built.has_value())
        {
            return std::unexpected{activity::describe(built.error())};
        }
        return std::move(*built);
    }

    std::expected<activity::Activity, std::string> read_activity(const std::filesystem::path & path)
    {
        const auto bytes = read_file(path);
        if(!bytes.has_value())
        {
            return std::unexpected{describe(bytes.error())};
        }
        auto built = activity_from_bytes(*bytes);
        if(!built.has_value())
        {
            return std::unexpected{std::format("{}: {}", path.string(), built.error())};
        }
        return std::move(*built);
    }

    std::expected<std::chrono::sys_seconds, std::string>
    activity_start(std::span<const std::byte> bytes)
    {
        const auto built = activity_from_bytes(bytes);
        if(!built.has_value())
        {
            return std::unexpected{built.error()};
        }
        if(!built->start_time.has_value())
        {
            return std::unexpected{std::string{"the activity does not state when it started"}};
        }
        return *built->start_time;
    }
}
