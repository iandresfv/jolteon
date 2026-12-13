#include <cstdio>
#include <exception>
#include <filesystem>
#include <iostream>
#include <print>
#include <vector>

#include <CLI/CLI.hpp>

#include "jolteon/cli/check.h"
#include "jolteon/cli/dump.h"
#include "jolteon/cli/exit_code.h"
#include "jolteon/support/version.h"

namespace
{
    int run(int argc, char ** argv)
    {
        CLI::App app{"Reads the activity files a sports watch writes.", "jolteon"};
        app.set_version_flag("--version", jolteon::support::version_line());
        app.require_subcommand(0, 1);

        std::vector<std::filesystem::path> check_paths{};
        auto * check = app.add_subcommand(
            "check", "Report whether each FIT file decodes, or the error and its byte offset");
        check->add_option("files", check_paths, "FIT files")->required();

        std::filesystem::path dump_path{};
        jolteon::cli::DumpOptions dump_options{};
        auto * dump = app.add_subcommand("dump", "Print every message and field of a FIT file");
        dump->add_option("file", dump_path, "FIT file")->required();
        dump->add_option("--message", dump_options.message,
                         "Only messages with this global number");
        dump->add_option("--limit", dump_options.limit, "Print at most this many messages");
        dump->add_flag("--canonical", dump_options.canonical,
                       "One stable line per message, keyed by numbers");
        dump->add_flag("--raw", dump_options.raw,
                       "Numbers and raw values instead of names and units");
        dump->add_flag("--show-serial", dump_options.show_serial, "Print device serial numbers");

        try
        {
            app.parse(argc, argv);
        }
        catch(const CLI::ParseError & error)
        {
            return app.exit(error) == 0 ? jolteon::cli::exit_success : jolteon::cli::exit_usage;
        }

        if(check->parsed())
        {
            return jolteon::cli::check(check_paths, std::cout, std::cerr);
        }
        if(dump->parsed())
        {
            return jolteon::cli::dump(dump_path, dump_options, std::cout, std::cerr);
        }
        std::print("{}", app.help());
        return jolteon::cli::exit_success;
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
    return jolteon::cli::exit_failure;
}
