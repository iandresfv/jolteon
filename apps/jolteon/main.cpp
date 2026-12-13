#include <cstdio>
#include <exception>
#include <print>

#include <CLI/CLI.hpp>

#include "jolteon/support/version.h"

namespace
{
    constexpr int exit_usage{2};
    constexpr int exit_failure{1};

    int run(int argc, char ** argv)
    {
        CLI::App app{"Reads the activity files a sports watch writes.", "jolteon"};
        app.set_version_flag("--version", jolteon::support::version_line());

        try
        {
            app.parse(argc, argv);
        }
        catch(const CLI::ParseError & error)
        {
            return app.exit(error) == 0 ? 0 : exit_usage;
        }

        std::print("{}", app.help());
        return 0;
    }

    void report_fatal(const char * message) noexcept
    {
        static_cast<void>(std::fputs("jolteon: ", stderr));
        static_cast<void>(std::fputs(message, stderr));
        static_cast<void>(std::fputs("\n", stderr));
    }
}

int main(int argc, char ** argv)
{
    try
    {
        return run(argc, argv);
    }
    catch(const std::exception & error)
    {
        report_fatal(error.what());
    }
    catch(...)
    {
        report_fatal("unknown error");
    }
    return exit_failure;
}
