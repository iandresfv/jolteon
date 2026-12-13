#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace jolteon::support
{
    enum class Align : std::uint8_t
    {
        left,
        right,
    };

    struct Column
    {
        std::string heading{};
        Align align{Align::left};
    };

    class Table
    {
    public:
        explicit Table(std::vector<Column> table_columns);

        void add_row(std::vector<std::string> cells);
        [[nodiscard]] std::string render() const;

    private:
        std::vector<Column> columns;
        std::vector<std::vector<std::string>> rows{};
    };
}
