#include "jolteon/profile/profile.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace jolteon::profile
{
    namespace
    {
        constexpr FieldInfo plain(std::uint16_t message, std::uint8_t number, std::string_view name,
                                  std::string_view units)
        {
            return FieldInfo{.message = message,
                             .number = number,
                             .name = name,
                             .kind = FieldKind::number,
                             .scale = 1.0,
                             .offset = 0.0,
                             .units = units,
                             .enum_type = {}};
        }

        constexpr FieldInfo scaled(std::uint16_t message, std::uint8_t number,
                                   std::string_view name, double scale, double offset,
                                   std::string_view units)
        {
            return FieldInfo{.message = message,
                             .number = number,
                             .name = name,
                             .kind = FieldKind::number,
                             .scale = scale,
                             .offset = offset,
                             .units = units,
                             .enum_type = {}};
        }

        constexpr FieldInfo of_kind(std::uint16_t message, std::uint8_t number,
                                    std::string_view name, FieldKind kind, std::string_view units)
        {
            return FieldInfo{.message = message,
                             .number = number,
                             .name = name,
                             .kind = kind,
                             .scale = 1.0,
                             .offset = 0.0,
                             .units = units,
                             .enum_type = {}};
        }

        constexpr FieldInfo date_time(std::uint16_t message, std::uint8_t number,
                                      std::string_view name)
        {
            return of_kind(message, number, name, FieldKind::date_time, "s");
        }

        constexpr FieldInfo position(std::uint16_t message, std::uint8_t number,
                                     std::string_view name)
        {
            return of_kind(message, number, name, FieldKind::semicircles, "semicircles");
        }

        constexpr FieldInfo text(std::uint16_t message, std::uint8_t number, std::string_view name)
        {
            return of_kind(message, number, name, FieldKind::string, "");
        }

        constexpr FieldInfo enumerated(std::uint16_t message, std::uint8_t number,
                                       std::string_view name, std::string_view type)
        {
            return FieldInfo{.message = message,
                             .number = number,
                             .name = name,
                             .kind = FieldKind::enumeration,
                             .scale = 1.0,
                             .offset = 0.0,
                             .units = "",
                             .enum_type = type};
        }

        using messages::activity;
        using messages::developer_data_id;
        using messages::device_info;
        using messages::event;
        using messages::field_description;
        using messages::file_id;
        using messages::hrv;
        using messages::lap;
        using messages::record;
        using messages::session;
        using messages::sport;

        constexpr std::array message_table{
            MessageInfo{.number = file_id, .name = "file_id"},
            MessageInfo{.number = sport, .name = "sport"},
            MessageInfo{.number = session, .name = "session"},
            MessageInfo{.number = lap, .name = "lap"},
            MessageInfo{.number = record, .name = "record"},
            MessageInfo{.number = event, .name = "event"},
            MessageInfo{.number = device_info, .name = "device_info"},
            MessageInfo{.number = activity, .name = "activity"},
            MessageInfo{.number = hrv, .name = "hrv"},
            MessageInfo{.number = field_description, .name = "field_description"},
            MessageInfo{.number = developer_data_id, .name = "developer_data_id"},
        };

        constexpr std::array field_table{
            enumerated(file_id, 0, "type", "file"),
            enumerated(file_id, 1, "manufacturer", "manufacturer"),
            plain(file_id, 2, "product", ""),
            plain(file_id, 3, "serial_number", ""),
            date_time(file_id, 4, "time_created"),
            text(file_id, 8, "product_name"),

            enumerated(sport, 0, "sport", "sport"),
            enumerated(sport, 1, "sub_sport", "sub_sport"),
            text(sport, 3, "name"),

            date_time(session, 253, "timestamp"),
            plain(session, 254, "message_index", ""),
            date_time(session, 2, "start_time"),
            enumerated(session, 5, "sport", "sport"),
            enumerated(session, 6, "sub_sport", "sub_sport"),
            scaled(session, 7, "total_elapsed_time", 1000, 0, "s"),
            scaled(session, 8, "total_timer_time", 1000, 0, "s"),
            scaled(session, 9, "total_distance", 100, 0, "m"),
            plain(session, 11, "total_calories", "kcal"),
            scaled(session, 14, "avg_speed", 1000, 0, "m/s"),
            scaled(session, 15, "max_speed", 1000, 0, "m/s"),
            plain(session, 16, "avg_heart_rate", "bpm"),
            plain(session, 17, "max_heart_rate", "bpm"),
            plain(session, 18, "avg_cadence", "rpm"),
            plain(session, 19, "max_cadence", "rpm"),
            plain(session, 20, "avg_power", "watts"),
            plain(session, 21, "max_power", "watts"),
            plain(session, 22, "total_ascent", "m"),
            plain(session, 23, "total_descent", "m"),
            scaled(session, 24, "total_training_effect", 10, 0, ""),
            plain(session, 26, "num_laps", ""),
            scaled(session, 124, "enhanced_avg_speed", 1000, 0, "m/s"),
            scaled(session, 125, "enhanced_max_speed", 1000, 0, "m/s"),

            date_time(lap, 253, "timestamp"),
            plain(lap, 254, "message_index", ""),
            date_time(lap, 2, "start_time"),
            scaled(lap, 7, "total_elapsed_time", 1000, 0, "s"),
            scaled(lap, 8, "total_timer_time", 1000, 0, "s"),
            scaled(lap, 9, "total_distance", 100, 0, "m"),
            plain(lap, 11, "total_calories", "kcal"),
            scaled(lap, 13, "avg_speed", 1000, 0, "m/s"),
            scaled(lap, 14, "max_speed", 1000, 0, "m/s"),
            plain(lap, 15, "avg_heart_rate", "bpm"),
            plain(lap, 16, "max_heart_rate", "bpm"),
            plain(lap, 17, "avg_cadence", "rpm"),
            plain(lap, 18, "max_cadence", "rpm"),
            plain(lap, 19, "avg_power", "watts"),
            plain(lap, 20, "max_power", "watts"),
            plain(lap, 21, "total_ascent", "m"),
            plain(lap, 22, "total_descent", "m"),
            enumerated(lap, 23, "intensity", "intensity"),
            enumerated(lap, 24, "lap_trigger", "lap_trigger"),
            enumerated(lap, 25, "sport", "sport"),
            scaled(lap, 110, "enhanced_avg_speed", 1000, 0, "m/s"),
            scaled(lap, 111, "enhanced_max_speed", 1000, 0, "m/s"),

            date_time(record, 253, "timestamp"),
            position(record, 0, "position_lat"),
            position(record, 1, "position_long"),
            scaled(record, 2, "altitude", 5, 500, "m"),
            plain(record, 3, "heart_rate", "bpm"),
            plain(record, 4, "cadence", "rpm"),
            scaled(record, 5, "distance", 100, 0, "m"),
            scaled(record, 6, "speed", 1000, 0, "m/s"),
            plain(record, 7, "power", "watts"),
            plain(record, 13, "temperature", "C"),
            scaled(record, 39, "vertical_oscillation", 10, 0, "mm"),
            scaled(record, 40, "stance_time_percent", 100, 0, "percent"),
            scaled(record, 41, "stance_time", 10, 0, "ms"),
            scaled(record, 53, "fractional_cadence", 128, 0, "rpm"),
            scaled(record, 73, "enhanced_speed", 1000, 0, "m/s"),
            scaled(record, 78, "enhanced_altitude", 5, 500, "m"),
            scaled(record, 83, "vertical_ratio", 100, 0, "percent"),
            scaled(record, 84, "stance_time_balance", 100, 0, "percent"),
            scaled(record, 85, "step_length", 10, 0, "mm"),
            scaled(record, 108, "enhanced_respiration_rate", 100, 0, "breaths/min"),

            date_time(event, 253, "timestamp"),
            enumerated(event, 0, "event", "event"),
            enumerated(event, 1, "event_type", "event_type"),
            plain(event, 3, "data", ""),
            plain(event, 4, "event_group", ""),

            date_time(device_info, 253, "timestamp"),
            plain(device_info, 0, "device_index", ""),
            enumerated(device_info, 2, "manufacturer", "manufacturer"),
            plain(device_info, 3, "serial_number", ""),
            plain(device_info, 4, "product", ""),
            scaled(device_info, 5, "software_version", 100, 0, ""),
            text(device_info, 27, "product_name"),

            date_time(activity, 253, "timestamp"),
            scaled(activity, 0, "total_timer_time", 1000, 0, "s"),
            plain(activity, 1, "num_sessions", ""),
            plain(activity, 2, "type", ""),
            of_kind(activity, 5, "local_timestamp", FieldKind::local_date_time, "s"),

            scaled(hrv, 0, "time", 1000, 0, "s"),

            plain(field_description, 0, "developer_data_index", ""),
            plain(field_description, 1, "field_definition_number", ""),
            plain(field_description, 2, "fit_base_type_id", ""),
            text(field_description, 3, "field_name"),
            text(field_description, 8, "units"),

            plain(developer_data_id, 0, "developer_id", ""),
            plain(developer_data_id, 1, "application_id", ""),
            plain(developer_data_id, 2, "manufacturer_id", ""),
            plain(developer_data_id, 3, "developer_data_index", ""),
            plain(developer_data_id, 4, "application_version", ""),
        };

        constexpr std::array enum_table{
            EnumValue{.type = "file", .value = 4, .name = "activity"},
            EnumValue{.type = "manufacturer", .value = 1, .name = "garmin"},
            EnumValue{.type = "manufacturer", .value = 255, .name = "development"},
            EnumValue{.type = "sport", .value = 0, .name = "generic"},
            EnumValue{.type = "sport", .value = 1, .name = "running"},
            EnumValue{.type = "sport", .value = 2, .name = "cycling"},
            EnumValue{.type = "sport", .value = 4, .name = "fitness_equipment"},
            EnumValue{.type = "sport", .value = 5, .name = "swimming"},
            EnumValue{.type = "sport", .value = 10, .name = "training"},
            EnumValue{.type = "sport", .value = 11, .name = "walking"},
            EnumValue{.type = "sport", .value = 17, .name = "hiking"},
            EnumValue{.type = "sub_sport", .value = 0, .name = "generic"},
            EnumValue{.type = "sub_sport", .value = 1, .name = "treadmill"},
            EnumValue{.type = "sub_sport", .value = 2, .name = "street"},
            EnumValue{.type = "sub_sport", .value = 3, .name = "trail"},
            EnumValue{.type = "sub_sport", .value = 4, .name = "track"},
            EnumValue{.type = "sub_sport", .value = 45, .name = "indoor_running"},
            EnumValue{.type = "event", .value = 0, .name = "timer"},
            EnumValue{.type = "event", .value = 9, .name = "lap"},
            EnumValue{.type = "event", .value = 26, .name = "activity"},
            EnumValue{.type = "event_type", .value = 0, .name = "start"},
            EnumValue{.type = "event_type", .value = 1, .name = "stop"},
            EnumValue{.type = "event_type", .value = 4, .name = "stop_all"},
            EnumValue{.type = "intensity", .value = 0, .name = "active"},
            EnumValue{.type = "intensity", .value = 1, .name = "rest"},
            EnumValue{.type = "intensity", .value = 2, .name = "warmup"},
            EnumValue{.type = "intensity", .value = 3, .name = "cooldown"},
            EnumValue{.type = "lap_trigger", .value = 0, .name = "manual"},
            EnumValue{.type = "lap_trigger", .value = 1, .name = "time"},
            EnumValue{.type = "lap_trigger", .value = 2, .name = "distance"},
            EnumValue{.type = "lap_trigger", .value = 3, .name = "position_start"},
            EnumValue{.type = "lap_trigger", .value = 4, .name = "position_lap"},
            EnumValue{.type = "lap_trigger", .value = 7, .name = "session_end"},
        };
    }

    std::optional<std::string_view> message_name(std::uint16_t message)
    {
        const auto * const found = std::ranges::find(message_table, message, &MessageInfo::number);
        if(found == message_table.end())
        {
            return std::nullopt;
        }
        return found->name;
    }

    std::optional<FieldInfo> find_field(std::uint16_t message, std::uint8_t field)
    {
        const auto * const found =
            std::ranges::find_if(field_table, [message, field](const FieldInfo & info)
                                 { return info.message == message && info.number == field; });
        if(found == field_table.end())
        {
            return std::nullopt;
        }
        return *found;
    }

    std::optional<std::string_view> enum_name(std::string_view type, std::uint64_t value)
    {
        const auto * const found =
            std::ranges::find_if(enum_table, [type, value](const EnumValue & entry)
                                 { return entry.type == type && entry.value == value; });
        if(found == enum_table.end())
        {
            return std::nullopt;
        }
        return found->name;
    }

    std::span<const MessageInfo> all_messages()
    {
        return message_table;
    }

    std::span<const FieldInfo> all_fields()
    {
        return field_table;
    }

    std::span<const EnumValue> all_enum_values()
    {
        return enum_table;
    }
}
