#include <algorithm>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/profile/profile.h"

using jolteon::profile::all_enum_values;
using jolteon::profile::all_fields;
using jolteon::profile::all_messages;
using jolteon::profile::enum_name;
using jolteon::profile::FieldInfo;
using jolteon::profile::FieldKind;
using jolteon::profile::find_field;
using jolteon::profile::message_name;

namespace
{
    void expect_field(std::uint16_t message, std::uint8_t number, std::string_view name,
                      double scale, double offset, std::string_view units)
    {
        const auto field = find_field(message, number);
        if(!field.has_value())
        {
            ADD_FAILURE() << "no field " << name;
            return;
        }
        EXPECT_EQ(field->name, name);
        EXPECT_DOUBLE_EQ(field->scale, scale) << name;
        EXPECT_DOUBLE_EQ(field->offset, offset) << name;
        EXPECT_EQ(field->units, units);
    }

    std::optional<FieldKind> kind_of(std::uint16_t message, std::uint8_t number)
    {
        return find_field(message, number)
            .transform([](const FieldInfo & field) { return field.kind; });
    }
}

TEST(Profile, NamesTheSupportedMessages)
{
    EXPECT_EQ(message_name(0), "file_id");
    EXPECT_EQ(message_name(12), "sport");
    EXPECT_EQ(message_name(18), "session");
    EXPECT_EQ(message_name(19), "lap");
    EXPECT_EQ(message_name(20), "record");
    EXPECT_EQ(message_name(21), "event");
    EXPECT_EQ(message_name(23), "device_info");
    EXPECT_EQ(message_name(34), "activity");
    EXPECT_EQ(message_name(78), "hrv");
    EXPECT_EQ(message_name(206), "field_description");
    EXPECT_EQ(message_name(207), "developer_data_id");
}

TEST(Profile, KnowsNoNameForOtherMessages)
{
    EXPECT_FALSE(message_name(1).has_value());
    EXPECT_FALSE(message_name(0xFF00).has_value());
}

TEST(Profile, HasTheScaleOffsetAndUnitsOfSampleRows)
{
    expect_field(20, 2, "altitude", 5, 500, "m");
    expect_field(20, 3, "heart_rate", 1, 0, "bpm");
    expect_field(20, 5, "distance", 100, 0, "m");
    expect_field(20, 53, "fractional_cadence", 128, 0, "rpm");
    expect_field(20, 73, "enhanced_speed", 1000, 0, "m/s");
    expect_field(20, 78, "enhanced_altitude", 5, 500, "m");
    expect_field(18, 7, "total_elapsed_time", 1000, 0, "s");
    expect_field(18, 124, "enhanced_avg_speed", 1000, 0, "m/s");
    expect_field(19, 13, "avg_speed", 1000, 0, "m/s");
    expect_field(23, 5, "software_version", 100, 0, "");
    expect_field(78, 0, "time", 1000, 0, "s");
}

TEST(Profile, HasTheKindOfSampleRows)
{
    EXPECT_EQ(kind_of(20, 253), FieldKind::date_time);
    EXPECT_EQ(kind_of(20, 0), FieldKind::semicircles);
    EXPECT_EQ(kind_of(18, 5), FieldKind::enumeration);
    EXPECT_EQ(kind_of(0, 8), FieldKind::string);
    EXPECT_EQ(kind_of(34, 5), FieldKind::local_date_time);
}

TEST(Profile, KnowsNoOtherFields)
{
    EXPECT_FALSE(find_field(20, 200).has_value());
    EXPECT_FALSE(find_field(0xFF00, 0).has_value());
}

TEST(Profile, ListsEachMessageAndFieldPairOnce)
{
    auto keys = std::vector<std::pair<std::uint16_t, std::uint8_t>>{};
    for(const FieldInfo & field : all_fields())
    {
        keys.emplace_back(field.message, field.number);
    }
    std::ranges::sort(keys);
    EXPECT_EQ(std::ranges::adjacent_find(keys), keys.end());
}

TEST(Profile, NamesTheMessageOfEveryField)
{
    for(const FieldInfo & field : all_fields())
    {
        EXPECT_TRUE(message_name(field.message).has_value()) << field.name;
    }
    EXPECT_EQ(all_messages().size(), 11U);
}

TEST(Profile, NamesEnumValues)
{
    EXPECT_EQ(enum_name("file", 4), "activity");
    EXPECT_EQ(enum_name("sport", 1), "running");
    EXPECT_EQ(enum_name("sub_sport", 3), "trail");
    EXPECT_EQ(enum_name("event", 0), "timer");
    EXPECT_EQ(enum_name("event_type", 4), "stop_all");
    EXPECT_EQ(enum_name("manufacturer", 1), "garmin");
    EXPECT_FALSE(enum_name("sport", 254).has_value());
    EXPECT_FALSE(enum_name("unknown", 0).has_value());
}

TEST(Profile, ListsEachEnumValueOnce)
{
    auto keys = std::vector<std::pair<std::string_view, std::uint64_t>>{};
    for(const auto & entry : all_enum_values())
    {
        keys.emplace_back(entry.type, entry.value);
    }
    std::ranges::sort(keys);
    EXPECT_EQ(std::ranges::adjacent_find(keys), keys.end());
}
