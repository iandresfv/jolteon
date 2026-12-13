#pragma once

#include <cstdint>
#include <initializer_list>
#include <utility>
#include <vector>

#include "jolteon/fit/base_type.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/fit/value.h"

namespace jolteon::test
{
    inline fit::Message message(std::uint16_t global_number,
                                std::initializer_list<std::pair<std::uint8_t, fit::Value>> fields)
    {
        fit::Message built{};
        built.global_number = global_number;
        for(const auto & [number, value] : fields)
        {
            built.fields.push_back(
                fit::Field{.number = number, .base_type = fit::BaseType::uint32, .value = value});
        }
        return built;
    }

    inline fit::File file_of(std::vector<fit::Message> messages)
    {
        return fit::File{.header = {}, .messages = std::move(messages)};
    }
}
