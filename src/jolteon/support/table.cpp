#include "jolteon/support/table.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jolteon::support
{
    namespace
    {
        constexpr std::string_view column_gap{"  "};

        std::string aligned(const std::string & cell, std::size_t width, Align align)
        {
            if(align == Align::right)
            {
                return std::format("{:>{}}", cell, width);
            }
            return std::format("{:<{}}", cell, width);
        }

        std::string without_trailing_spaces(std::string line)
        {
            const auto last = line.find_last_not_of(' ');
            line.erase(last == std::string::npos ? 0 : last + 1);
            return line;
        }
    }

    Table::Table(std::vector<Column> table_columns) : columns{std::move(table_columns)} {}

    void Table::add_row(std::vector<std::string> cells)
    {
        cells.resize(columns.size());
        rows.push_back(std::move(cells));
    }

    std::string Table::render() const
    {
        const bool has_headings = std::ranges::any_of(columns, [](const Column & column)
                                                      { return !column.heading.empty(); });

        std::vector<std::size_t> widths(columns.size());
        for(std::size_t index{0}; index < columns.size(); ++index)
        {
            widths.at(index) = has_headings ? columns.at(index).heading.size() : 0;
            for(const auto & row : rows)
            {
                widths.at(index) = std::max(widths.at(index), row.at(index).size());
            }
        }

        const auto render_line = [this, &widths](const std::vector<std::string> & cells)
        {
            std::string line{};
            for(std::size_t index{0}; index < columns.size(); ++index)
            {
                if(index > 0)
                {
                    line += column_gap;
                }
                line += aligned(cells.at(index), widths.at(index), columns.at(index).align);
            }
            return without_trailing_spaces(line) + "\n";
        };

        std::string text{};
        if(has_headings)
        {
            text += render_line(columns | std::views::transform(&Column::heading) |
                                std::ranges::to<std::vector>());
        }
        for(const auto & row : rows)
        {
            text += render_line(row);
        }
        return text;
    }
}
