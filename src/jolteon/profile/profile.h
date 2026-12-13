#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace jolteon::profile
{
    enum class FieldKind : std::uint8_t
    {
        number,
        enumeration,
        date_time,
        local_date_time,
        semicircles,
        string,
    };

    struct FieldInfo
    {
        std::uint16_t message{};
        std::uint8_t number{};
        std::string_view name{};
        FieldKind kind{};
        double scale{1.0};
        double offset{0.0};
        std::string_view units{};
        std::string_view enum_type{};
    };

    struct MessageInfo
    {
        std::uint16_t number{};
        std::string_view name{};
    };

    struct EnumValue
    {
        std::string_view type{};
        std::uint64_t value{};
        std::string_view name{};
    };

    namespace messages
    {
        inline constexpr std::uint16_t file_id{0};
        inline constexpr std::uint16_t sport{12};
        inline constexpr std::uint16_t session{18};
        inline constexpr std::uint16_t lap{19};
        inline constexpr std::uint16_t record{20};
        inline constexpr std::uint16_t event{21};
        inline constexpr std::uint16_t device_info{23};
        inline constexpr std::uint16_t activity{34};
        inline constexpr std::uint16_t hrv{78};
        inline constexpr std::uint16_t field_description{206};
        inline constexpr std::uint16_t developer_data_id{207};
    }

    [[nodiscard]] std::optional<std::string_view> message_name(std::uint16_t message);
    [[nodiscard]] std::optional<FieldInfo> find_field(std::uint16_t message, std::uint8_t field);
    [[nodiscard]] std::optional<std::string_view> enum_name(std::string_view type,
                                                            std::uint64_t value);

    [[nodiscard]] std::span<const MessageInfo> all_messages();
    [[nodiscard]] std::span<const FieldInfo> all_fields();
    [[nodiscard]] std::span<const EnumValue> all_enum_values();
}
