#pragma once

#include <chrono>
#include <cstdint>

#include "jolteon/activity/activity.h"
#include "jolteon/support/fit_time.h"

namespace jolteon::test
{
    inline constexpr std::uint32_t sample_start{1100000000};

    inline std::chrono::sys_seconds at(std::uint32_t offset_s)
    {
        return support::from_fit_time(sample_start + offset_s);
    }

    inline activity::Activity sample_activity()
    {
        activity::Activity built{};
        built.sport = 1;
        built.sub_sport = 3;
        built.start_time = at(0);
        built.device = {.manufacturer = 255,
                        .product = 1,
                        .product_name = "Synthetic Watch",
                        .software_version = 12.34,
                        .serial_number = 12345};
        built.samples = {
            {.time = at(0),
             .latitude_deg = 1.0,
             .longitude_deg = -30.0,
             .altitude_m = 20.0,
             .distance_m = 0.0,
             .speed_mps = 3.0,
             .heart_rate_bpm = 120},
            {.time = at(10),
             .latitude_deg = 1.0001,
             .longitude_deg = -29.9999,
             .altitude_m = 21.5,
             .distance_m = 30.0,
             .speed_mps = 3.0,
             .heart_rate_bpm = 130},
        };
        built.laps = {
            {.totals = {.start_time = at(0),
                        .elapsed_s = 630.0,
                        .timer_s = 600.0,
                        .distance_m = 2000.0,
                        .avg_speed_mps = 3.3333,
                        .avg_heart_rate_bpm = 150,
                        .max_heart_rate_bpm = 165,
                        .avg_cadence_rpm = 85,
                        .ascent_m = 12},
             .intensity = 0,
             .trigger = 2},
            {.totals = {.start_time = at(630),
                        .elapsed_s = 300.0,
                        .timer_s = 290.5,
                        .distance_m = 1000.0,
                        .avg_speed_mps = 3.448},
             .intensity = 3,
             .trigger = 7},
        };
        built.sessions = {
            {.totals = {.start_time = at(0),
                        .elapsed_s = 930.0,
                        .timer_s = 890.5,
                        .distance_m = 3000.0,
                        .avg_speed_mps = 3.37,
                        .avg_heart_rate_bpm = 152,
                        .max_heart_rate_bpm = 171,
                        .ascent_m = 12,
                        .descent_m = 10,
                        .calories_kcal = 250},
             .sport = 1,
             .sub_sport = 3},
        };
        built.pauses = {{.from = at(300), .to = at(330)}};
        built.rr_intervals_s = {0.8, 0.81, 0.795};
        built.message_counts = {{0, 1}, {18, 1}, {19, 2}, {20, 2}, {65280, 3}};
        return built;
    }
}
