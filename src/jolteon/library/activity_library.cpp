#include "jolteon/library/activity_library.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "jolteon/library/read_file.h"

namespace jolteon::library
{
    namespace
    {
        constexpr std::string_view export_suffix{"_ACTIVITY"};
        constexpr std::string_view partial_suffix{".partial"};

        std::optional<std::int64_t> whole_number(std::string_view digits)
        {
            if(digits.empty() || !std::ranges::all_of(digits, [](unsigned char next)
                                                      { return std::isdigit(next) != 0; }))
            {
                return std::nullopt;
            }
            std::int64_t value{};
            const char * const begin = std::to_address(digits.begin());
            const char * const end = std::to_address(digits.end());
            const auto [stop, error] = std::from_chars(begin, end, value);
            if(error != std::errc{} || stop != end)
            {
                return std::nullopt;
            }
            return value;
        }

        bool is_fit(const std::filesystem::path & file)
        {
            std::string extension = file.extension().string();
            std::ranges::transform(extension, extension.begin(), [](unsigned char next)
                                   { return static_cast<char>(std::tolower(next)); });
            return extension == ".fit";
        }

        IoError io_error(const std::filesystem::path & path, std::string reason)
        {
            return IoError{.path = path.string(), .reason = std::move(reason)};
        }

        std::expected<void, IoError> write_whole(const std::filesystem::path & path,
                                                 std::span<const std::byte> bytes)
        {
            std::ofstream output{path, std::ios::binary | std::ios::trunc};
            if(!output)
            {
                return std::unexpected{io_error(path, "cannot be created")};
            }
            std::ranges::transform(bytes, std::ostreambuf_iterator<char>{output},
                                   [](std::byte next) { return static_cast<char>(next); });
            output.close();
            if(!output)
            {
                return std::unexpected{io_error(path, "cannot be written")};
            }
            return {};
        }
    }

    std::filesystem::path activity_file_name(std::int64_t activity_id,
                                             std::chrono::sys_seconds start)
    {
        return std::filesystem::path{std::format("{:%Y}", start)} /
               std::format("{:%Y-%m-%dT%H%M%S}Z_{}.fit", start, activity_id);
    }

    std::optional<std::int64_t> activity_id_of(const std::filesystem::path & file)
    {
        if(!is_fit(file))
        {
            return std::nullopt;
        }
        const std::string stem = file.stem().string();
        const std::string_view name{stem};
        if(name.ends_with(export_suffix))
        {
            return whole_number(name.substr(0, name.size() - export_suffix.size()));
        }
        const auto separator = name.rfind('_');
        if(separator == std::string_view::npos)
        {
            return std::nullopt;
        }
        return whole_number(name.substr(separator + 1));
    }

    ActivityLibrary::ActivityLibrary(std::filesystem::path root, std::set<std::int64_t> ids)
        : directory{std::move(root)}, known{std::move(ids)}
    {
    }

    std::expected<ActivityLibrary, IoError>
    ActivityLibrary::open(const std::filesystem::path & root)
    {
        std::error_code error{};
        std::set<std::int64_t> ids{};
        if(!std::filesystem::exists(root, error))
        {
            return ActivityLibrary{root, std::move(ids)};
        }
        if(!std::filesystem::is_directory(root, error))
        {
            return std::unexpected{io_error(root, "not a directory")};
        }
        std::filesystem::recursive_directory_iterator walker{
            root, std::filesystem::directory_options::skip_permission_denied, error};
        for(; !error && walker != std::filesystem::recursive_directory_iterator{};
            walker.increment(error))
        {
            std::error_code ignored{};
            if(!walker->is_regular_file(ignored))
            {
                continue;
            }
            if(const auto id = activity_id_of(walker->path()); id.has_value())
            {
                ids.insert(*id);
            }
        }
        if(error)
        {
            return std::unexpected{io_error(root, error.message())};
        }
        return ActivityLibrary{root, std::move(ids)};
    }

    bool ActivityLibrary::contains(std::int64_t activity_id) const
    {
        return known.contains(activity_id);
    }

    std::expected<std::filesystem::path, IoError>
    ActivityLibrary::store(std::int64_t activity_id, std::chrono::sys_seconds start,
                           std::span<const std::byte> bytes)
    {
        std::filesystem::path target = directory / activity_file_name(activity_id, start);
        const std::filesystem::path partial =
            target.parent_path() / std::format(".{}{}", target.filename().string(), partial_suffix);
        std::error_code error{};
        std::filesystem::create_directories(target.parent_path(), error);
        if(error)
        {
            return std::unexpected{io_error(target.parent_path(), error.message())};
        }
        if(auto written = write_whole(partial, bytes); !written.has_value())
        {
            std::filesystem::remove(partial, error);
            return std::unexpected{written.error()};
        }
        std::filesystem::rename(partial, target, error);
        if(error)
        {
            const std::string reason = error.message();
            std::filesystem::remove(partial, error);
            return std::unexpected{io_error(target, reason)};
        }
        known.insert(activity_id);
        return target;
    }
}
