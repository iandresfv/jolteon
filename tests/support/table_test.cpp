#include <gtest/gtest.h>

#include "jolteon/support/table.h"

using jolteon::support::Align;
using jolteon::support::Table;

TEST(Table, AlignsEachColumnToItsWidestCell)
{
    Table table{{{.heading = "lap", .align = Align::right},
                 {.heading = "distance", .align = Align::right},
                 {.heading = "trigger", .align = Align::left}}};
    table.add_row({"1", "1.00 km", "distance"});
    table.add_row({"10", "0.25 km", "manual"});
    EXPECT_EQ(table.render(), "lap  distance  trigger\n"
                              "  1   1.00 km  distance\n"
                              " 10   0.25 km  manual\n");
}

TEST(Table, OmitsTheHeadingLineWhenNoColumnHasAHeading)
{
    Table table{{{.heading = "", .align = Align::left}, {.heading = "", .align = Align::left}}};
    table.add_row({"sport", "running"});
    table.add_row({"start", "2024-11-08T11:33:20Z"});
    EXPECT_EQ(table.render(), "sport  running\n"
                              "start  2024-11-08T11:33:20Z\n");
}

TEST(Table, FillsMissingCellsWithBlanks)
{
    Table table{{{.heading = "a", .align = Align::left}, {.heading = "b", .align = Align::left}}};
    table.add_row({"x"});
    EXPECT_EQ(table.render(), "a  b\nx\n");
}

TEST(Table, RendersOnlyTheHeadingsWithoutRows)
{
    const Table table{{{.heading = "time", .align = Align::left}}};
    EXPECT_EQ(table.render(), "time\n");
}
