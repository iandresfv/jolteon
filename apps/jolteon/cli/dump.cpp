#include "jolteon/cli/dump.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <ostream>
#include <print>
#include <ranges>
#include <string>
#include <vector>

#include "jolteon/cli/exit_code.h"
#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decode_error.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/fit/header.h"
#include "jolteon/fit/value.h"
#include "jolteon/library/read_file.h"

namespace jolteon::cli
{
    namespace
    {
        constexpr unsigned int nibble_bits{4};
        constexpr unsigned int low_nibble{0x0F};
        constexpr unsigned int profile_scale{1000};

        std::string protocol_text(std::uint8_t protocol)
        {
            return std::format("{}.{}", protocol >> nibble_bits, protocol & low_nibble);
        }

        std::string profile_text(std::uint16_t profile)
        {
            return std::format("{}.{:03}", profile / profile_scale, profile % profile_scale);
        }

        void print_header(std::size_t index, const fit::File & file, std::ostream & out)
        {
            const fit::Header & header = file.header;
            std::println(
                out, "file {}: header_size={} protocol={} profile={} data_size={} messages={}",
                index + 1, header.header_size, protocol_text(header.protocol_version),
                profile_text(header.profile_version), header.data_size, file.messages.size());
        }

        void print_message(const fit::Message & message, std::ostream & out)
        {
            std::println(out, "message {} local={} offset={}", message.global_number,
                         message.local_type, message.offset);
            for(const fit::Field & field : message.fields)
            {
                std::println(out, "  {:>3} {:<7} = {}", field.number, fit::name(field.base_type),
                             fit::format_value(field.value));
            }
            for(const fit::DeveloperField & field : message.developer_fields)
            {
                std::println(out, "  dev {}:{} = {}", field.developer_index, field.number,
                             fit::format_value(fit::Value{field.bytes}));
            }
        }

        void print_canonical(const fit::Message & message, std::ostream & out)
        {
            auto present = message.fields |
                           std::views::filter([](const fit::Field & field)
                                              { return !fit::is_absent(field.value); }) |
                           std::ranges::to<std::vector>();
            std::ranges::stable_sort(present, {}, &fit::Field::number);

            std::string line{std::format("message {}", message.global_number)};
            for(const fit::Field & field : present)
            {
                line += std::format(" | {}={}", field.number, fit::canonical_value(field.value));
            }
            std::println(out, "{}", line);
        }

        bool selected(const fit::Message & message, const DumpOptions & options)
        {
            return !options.message.has_value() || message.global_number == *options.message;
        }
    }

    void print_dump(const std::vector<fit::File> & files, const DumpOptions & options,
                    std::ostream & out)
    {
        std::size_t printed{0};
        for(std::size_t index{0}; index < files.size(); ++index)
        {
            const fit::File & file = files.at(index);
            if(!options.canonical)
            {
                print_header(index, file, out);
            }
            for(const fit::Message & message : file.messages)
            {
                if(!selected(message, options))
                {
                    continue;
                }
                if(options.limit.has_value() && printed >= *options.limit)
                {
                    return;
                }
                if(options.canonical)
                {
                    print_canonical(message, out);
                }
                else
                {
                    print_message(message, out);
                }
                ++printed;
            }
        }
    }

    int dump(const std::filesystem::path & path, const DumpOptions & options, std::ostream & out,
             std::ostream & err)
    {
        const auto bytes = library::read_file(path);
        if(!bytes.has_value())
        {
            std::println(err, "{}", library::describe(bytes.error()));
            return exit_failure;
        }
        const auto files = fit::decode(*bytes);
        if(!files.has_value())
        {
            std::println(err, "{}: {}", path.string(), fit::describe(files.error()));
            return exit_failure;
        }
        print_dump(*files, options, out);
        return exit_success;
    }
}
