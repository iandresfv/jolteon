#include "jolteon/cli/load.h"

#include <expected>
#include <filesystem>
#include <format>
#include <string>
#include <utility>

#include "jolteon/activity/activity.h"
#include "jolteon/activity/builder.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/library/read_file.h"

namespace jolteon::cli
{
    std::expected<activity::Activity, std::string> load_activity(const std::filesystem::path & path)
    {
        const auto bytes = library::read_file(path);
        if(!bytes.has_value())
        {
            return std::unexpected{library::describe(bytes.error())};
        }
        const auto files = fit::decode(*bytes);
        if(!files.has_value())
        {
            return std::unexpected{
                std::format("{}: {}", path.string(), fit::describe(files.error()))};
        }
        auto built = activity::build(files->front());
        if(!built.has_value())
        {
            return std::unexpected{
                std::format("{}: {}", path.string(), activity::describe(built.error()))};
        }
        return std::move(*built);
    }
}
