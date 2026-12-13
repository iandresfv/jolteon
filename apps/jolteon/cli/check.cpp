#include "jolteon/cli/check.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <format>
#include <functional>
#include <ostream>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "jolteon/cli/exit_code.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/library/read_file.h"

namespace jolteon::cli
{
    namespace
    {
        std::string counted(std::size_t count, std::string_view noun)
        {
            return std::format("{} {}{}", count, noun, count == 1 ? "" : "s");
        }

        std::size_t count_messages(const std::vector<fit::File> & files)
        {
            return std::ranges::fold_left(
                files | std::views::transform([](const fit::File & file)
                                              { return file.messages.size(); }),
                std::size_t{0}, std::plus{});
        }
    }

    int check(const std::vector<std::filesystem::path> & paths, std::ostream & out,
              std::ostream & err)
    {
        int status{exit_success};
        for(const auto & path : paths)
        {
            const auto bytes = library::read_file(path);
            if(!bytes.has_value())
            {
                std::println(err, "{}", library::describe(bytes.error()));
                status = exit_failure;
                continue;
            }
            const auto files = fit::decode(*bytes);
            if(!files.has_value())
            {
                std::println(err, "{}: {}", path.string(), fit::describe(files.error()));
                status = exit_failure;
                continue;
            }
            std::println(out, "{}: valid, {}, {}", path.string(), counted(files->size(), "file"),
                         counted(count_messages(*files), "message"));
        }
        return status;
    }
}
