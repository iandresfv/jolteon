#include "jolteon/library/find_activities.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <map>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/library/read_activity.h"
#include "jolteon/library/read_file.h"

namespace jolteon::library
{
    namespace
    {
        struct Identity
        {
            std::uint32_t serial_number{};
            std::chrono::sys_seconds time_created{};

            auto operator<=>(const Identity &) const = default;
        };

        std::optional<Identity> identity_of(const activity::Activity & activity)
        {
            if(!activity.device.serial_number.has_value() || !activity.time_created.has_value())
            {
                return std::nullopt;
            }
            return Identity{.serial_number = *activity.device.serial_number,
                            .time_created = *activity.time_created};
        }

        bool is_fit_file(const std::filesystem::directory_entry & entry)
        {
            std::error_code ignored{};
            if(!entry.is_regular_file(ignored))
            {
                return false;
            }
            std::string extension = entry.path().extension().string();
            std::ranges::transform(extension, extension.begin(), [](unsigned char letter)
                                   { return static_cast<char>(std::tolower(letter)); });
            return extension == ".fit";
        }

        std::expected<std::vector<std::filesystem::path>, IoError>
        fit_files_under(const std::filesystem::path & directory)
        {
            std::error_code error{};
            if(!std::filesystem::is_directory(directory, error))
            {
                return std::unexpected{
                    IoError{.path = directory.string(),
                            .reason = error ? error.message() : "not a directory"}};
            }
            std::vector<std::filesystem::path> paths{};
            std::filesystem::recursive_directory_iterator walker{
                directory, std::filesystem::directory_options::skip_permission_denied, error};
            for(; !error && walker != std::filesystem::recursive_directory_iterator{};
                walker.increment(error))
            {
                if(is_fit_file(*walker))
                {
                    paths.push_back(walker->path());
                }
            }
            if(error)
            {
                return std::unexpected{
                    IoError{.path = directory.string(), .reason = error.message()}};
            }
            std::ranges::sort(paths);
            return paths;
        }
    }

    std::expected<Discovery, IoError> find_activities(const std::filesystem::path & directory)
    {
        const auto paths = fit_files_under(directory);
        if(!paths.has_value())
        {
            return std::unexpected{paths.error()};
        }
        Discovery discovery{};
        std::map<Identity, std::filesystem::path> seen{};
        for(const std::filesystem::path & path : *paths)
        {
            auto read = read_activity(path);
            if(!read.has_value())
            {
                discovery.skipped.push_back(SkippedFile{.path = path, .message = read.error()});
                continue;
            }
            if(const auto identity = identity_of(*read); identity.has_value())
            {
                const auto [first, inserted] = seen.try_emplace(*identity, path);
                if(!inserted)
                {
                    discovery.skipped.push_back(
                        SkippedFile{.path = path,
                                    .message = std::format("{}: the same activity as {}",
                                                           path.string(), first->second.string())});
                    continue;
                }
            }
            discovery.activities.push_back(
                FoundActivity{.path = path, .activity = std::move(*read)});
        }
        return discovery;
    }
}
