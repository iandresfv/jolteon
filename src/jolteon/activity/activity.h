#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace jolteon::activity
{
    struct Sample
    {
        std::chrono::sys_seconds time{};
        std::optional<double> latitude_deg{};
        std::optional<double> longitude_deg{};
        std::optional<double> altitude_m{};
        std::optional<double> distance_m{};
        std::optional<double> speed_mps{};
        std::optional<std::uint8_t> heart_rate_bpm{};
        std::optional<double> cadence_rpm{};
        std::optional<std::uint16_t> power_w{};
        std::optional<std::int8_t> temperature_c{};
        std::optional<double> vertical_oscillation_mm{};
        std::optional<double> stance_time_ms{};
        std::optional<double> stance_time_percent{};
        std::optional<double> stance_time_balance_percent{};
        std::optional<double> vertical_ratio_percent{};
        std::optional<double> step_length_mm{};
        std::optional<double> respiration_rate_per_min{};

        bool operator==(const Sample &) const = default;
    };

    struct Totals
    {
        std::optional<std::chrono::sys_seconds> start_time{};
        std::optional<double> elapsed_s{};
        std::optional<double> timer_s{};
        std::optional<double> distance_m{};
        std::optional<double> avg_speed_mps{};
        std::optional<double> max_speed_mps{};
        std::optional<std::uint8_t> avg_heart_rate_bpm{};
        std::optional<std::uint8_t> max_heart_rate_bpm{};
        std::optional<std::uint8_t> avg_cadence_rpm{};
        std::optional<std::uint8_t> max_cadence_rpm{};
        std::optional<std::uint16_t> avg_power_w{};
        std::optional<std::uint16_t> max_power_w{};
        std::optional<std::uint16_t> ascent_m{};
        std::optional<std::uint16_t> descent_m{};
        std::optional<std::uint16_t> calories_kcal{};

        bool operator==(const Totals &) const = default;
    };

    struct Lap
    {
        Totals totals{};
        std::optional<std::uint8_t> intensity{};
        std::optional<std::uint8_t> trigger{};

        bool operator==(const Lap &) const = default;
    };

    struct Session
    {
        Totals totals{};
        std::optional<std::uint8_t> sport{};
        std::optional<std::uint8_t> sub_sport{};
        std::optional<double> training_effect{};
        std::optional<std::uint16_t> lap_count{};

        bool operator==(const Session &) const = default;
    };

    struct Pause
    {
        std::chrono::sys_seconds from{};
        std::chrono::sys_seconds to{};

        bool operator==(const Pause &) const = default;
    };

    struct Device
    {
        std::optional<std::uint16_t> manufacturer{};
        std::optional<std::uint16_t> product{};
        std::optional<std::string> product_name{};
        std::optional<double> software_version{};
        std::optional<std::uint32_t> serial_number{};

        bool operator==(const Device &) const = default;
    };

    struct Activity
    {
        std::optional<std::uint8_t> sport{};
        std::optional<std::uint8_t> sub_sport{};
        std::optional<std::chrono::sys_seconds> start_time{};
        std::optional<std::chrono::sys_seconds> time_created{};
        std::optional<std::chrono::seconds> utc_offset{};
        Device device{};
        std::vector<Sample> samples{};
        std::vector<Lap> laps{};
        std::vector<Session> sessions{};
        std::vector<Pause> pauses{};
        std::vector<double> rr_intervals_s{};
        std::map<std::uint16_t, std::size_t> message_counts{};

        bool operator==(const Activity &) const = default;
    };
}
