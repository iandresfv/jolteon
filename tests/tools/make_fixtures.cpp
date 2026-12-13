#include <cstddef>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <ios>
#include <print>
#include <span>
#include <string_view>

#include "support/fixtures.h"

namespace
{
    constexpr int exit_failure{1};
    constexpr int exit_usage{2};

    bool write(const std::filesystem::path & path, std::span<const std::byte> bytes)
    {
        std::ofstream output{path, std::ios::binary | std::ios::trunc};
        for(const std::byte next : bytes)
        {
            output.put(static_cast<char>(next));
        }
        return static_cast<bool>(output);
    }

    int run(std::span<char *> arguments)
    {
        if(arguments.size() != 2)
        {
            std::println(stderr, "usage: make_fixtures DIRECTORY");
            return exit_usage;
        }
        const std::filesystem::path directory{std::string_view{arguments[1]}};
        std::filesystem::create_directories(directory);
        for(const auto & fixture : jolteon::test::fixtures())
        {
            if(!write(directory / fixture.name, fixture.bytes))
            {
                std::println(stderr, "make_fixtures: cannot write {}", fixture.name);
                return exit_failure;
            }
            std::println("{}", (directory / fixture.name).string());
        }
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
