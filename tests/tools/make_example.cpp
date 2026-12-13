#include <cstddef>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <ios>
#include <print>
#include <span>
#include <string_view>

#include "support/example.h"

namespace
{
    constexpr int exit_failure{1};
    constexpr int exit_usage{2};

    int run(std::span<char *> arguments)
    {
        if(arguments.size() != 2)
        {
            std::println(stderr, "usage: make_example FILE");
            return exit_usage;
        }
        const std::filesystem::path path{std::string_view{arguments[1]}};
        std::ofstream output{path, std::ios::binary | std::ios::trunc};
        for(const std::byte next : jolteon::test::morning_run())
        {
            output.put(static_cast<char>(next));
        }
        if(!output)
        {
            std::println(stderr, "make_example: cannot write {}", path.string());
            return exit_failure;
        }
        std::println("{}", path.string());
        return 0;
    }
}

int main(int argc, char ** argv)
{
    try
    {
        return run(std::span{argv, static_cast<std::size_t>(argc)});
    }
    catch(const std::exception & error)
    {
        static_cast<void>(std::fputs(error.what(), stderr));
        static_cast<void>(std::fputs("\n", stderr));
    }
    return exit_failure;
}
