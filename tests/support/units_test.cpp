#include <format>

#include <gtest/gtest.h>

#include "jolteon/support/units.h"

using jolteon::support::apply_scale;
using jolteon::support::format_pace;
using jolteon::support::pace_s_per_km;
using jolteon::support::semicircles_to_degrees;

TEST(SemicirclesToDegrees, MapsHalfTheRangeToAQuarterTurn)
{
    EXPECT_DOUBLE_EQ(semicircles_to_degrees(0), 0.0);
    EXPECT_DOUBLE_EQ(semicircles_to_degrees(1073741824), 90.0);
    EXPECT_DOUBLE_EQ(semicircles_to_degrees(-1073741824), -90.0);
    EXPECT_DOUBLE_EQ(semicircles_to_degrees(-2147483647 - 1), -180.0);
}

TEST(SemicirclesToDegrees, KeepsTheSignOfSouthAndWest)
{
    EXPECT_NEAR(semicircles_to_degrees(11930465), 1.0, 1e-7);
    EXPECT_NEAR(semicircles_to_degrees(-357913941), -30.0, 1e-7);
}

TEST(ApplyScale, DividesByTheScaleThenSubtractsTheOffset)
{
    EXPECT_DOUBLE_EQ(apply_scale(2600.0, 5.0, 500.0), 20.0);
    EXPECT_DOUBLE_EQ(apply_scale(0.0, 5.0, 500.0), -500.0);
    EXPECT_DOUBLE_EQ(apply_scale(3000.0, 1000.0, 0.0), 3.0);
    EXPECT_DOUBLE_EQ(apply_scale(142.0, 1.0, 0.0), 142.0);
}

TEST(ApplyScale, RoundsOnceSoDecimalValuesPrintAsWritten)
{
    EXPECT_EQ(apply_scale(2601.0, 5.0, 500.0), 20.2);
    EXPECT_EQ(std::format("{}", apply_scale(2601.0, 5.0, 500.0)), "20.2");
    EXPECT_EQ(std::format("{}", apply_scale(2499.0, 5.0, 500.0)), "-0.2");
}

TEST(PaceSPerKm, IsTheTimeToCoverAKilometre)
{
    EXPECT_EQ(pace_s_per_km(4.0), 250.0);
    EXPECT_EQ(pace_s_per_km(2.5), 400.0);
}

TEST(PaceSPerKm, HasNoValueWithoutMovement)
{
    EXPECT_FALSE(pace_s_per_km(0.0).has_value());
    EXPECT_FALSE(pace_s_per_km(-1.0).has_value());
}

TEST(FormatPace, PrintsMinutesAndSecondsPerKilometre)
{
    EXPECT_EQ(format_pace(292.0), "4:52 /km");
    EXPECT_EQ(format_pace(1000.0 / 3.4246), "4:52 /km");
    EXPECT_EQ(format_pace(400.0), "6:40 /km");
}
