#include "support/example.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "support/fit_builder.h"

namespace jolteon::test
{
    namespace
    {
        constexpr std::uint32_t start_time{1163055600};
        constexpr std::uint32_t seed{20261108};
        constexpr std::uint32_t serial_number{12345};
        constexpr double start_latitude_deg{1.0};
        constexpr double start_longitude_deg{-30.0};
        constexpr double metres_per_degree_latitude{111320.0};
        constexpr double metres_per_degree_longitude{111303.0};
        constexpr double semicircles_per_degree{2147483648.0 / 180.0};
        constexpr double route_north_m{1500.0};
        constexpr double route_east_m{1000.0};
        constexpr double lap_m{1000.0};
        constexpr double total_m{5000.0};
        constexpr std::uint32_t pause_after_s{720};
        constexpr std::uint32_t pause_s{30};
        constexpr std::array<double, 5> lap_speeds_mps{3.25, 3.45, 3.45, 3.5, 3.65};

        constexpr std::uint8_t file_id_type{0};
        constexpr std::uint8_t device_info_type{1};
        constexpr std::uint8_t event_type{2};
        constexpr std::uint8_t sport_type{3};
        constexpr std::uint8_t record_type{4};
        constexpr std::uint8_t lap_type{5};
        constexpr std::uint8_t session_type{6};
        constexpr std::uint8_t activity_type{7};

        struct Point
        {
            std::uint32_t time{};
            double distance_m{};
            double speed_mps{};
            double altitude_m{};
            std::uint8_t heart_rate_bpm{};
            std::uint8_t cadence_rpm{};
        };

        struct Run
        {
            std::vector<Point> points{};
            std::size_t pause_after_index{};
        };

        std::vector<std::byte> text(const std::string & value, std::size_t size)
        {
            std::vector<std::byte> out(size, std::byte{0});
            for(std::size_t index{0}; index < value.size() && index < size; ++index)
            {
                out.at(index) = static_cast<std::byte>(value.at(index));
            }
            return out;
        }

        std::vector<std::byte> signed_little(std::int64_t value, std::size_t size)
        {
            return little(static_cast<std::uint64_t>(value), size);
        }

        std::vector<std::byte> scaled(double value, double scale, double offset, std::size_t size)
        {
            return little(static_cast<std::uint64_t>(std::llround((value + offset) * scale)), size);
        }

        int noise(std::mt19937 & engine, int spread)
        {
            const auto span = static_cast<std::uint32_t>((2 * spread) + 1);
            return static_cast<int>(engine() % span) - spread;
        }

        double hill_m(double distance_m)
        {
            const double phase = std::fmod(distance_m, 2500.0) / 2500.0;
            return phase < 0.5 ? 30.0 * phase : 30.0 * (1.0 - phase);
        }

        Run generate()
        {
            std::mt19937 engine{seed}; // NOLINT(cert-msc32-c,cert-msc51-cpp)
            Run run{};
            std::uint32_t time{start_time};
            double distance_m{0.0};
            for(;;)
            {
                const auto lap = static_cast<int>(
                    std::min(distance_m / lap_m, static_cast<double>(lap_speeds_mps.size() - 1)));
                const double speed_mps =
                    lap_speeds_mps.at(static_cast<std::size_t>(lap)) + (noise(engine, 5) * 0.01);
                const std::uint32_t elapsed_s = time - start_time;
                const double warm_up = std::min(elapsed_s, 180U) / 180.0;
                const double heart_rate = 108.0 + (40.0 * warm_up) + (elapsed_s / 250.0) +
                                          (lap == 4 ? 8.0 : 0.0) + noise(engine, 2);
                run.points.push_back(Point{
                    .time = time,
                    .distance_m = distance_m,
                    .speed_mps = speed_mps,
                    .altitude_m = 20.0 + hill_m(distance_m) + (noise(engine, 1) * 0.2),
                    .heart_rate_bpm = static_cast<std::uint8_t>(std::lround(heart_rate)),
                    .cadence_rpm = static_cast<std::uint8_t>(85 + lap + noise(engine, 1)),
                });
                if(distance_m >= total_m)
                {
                    return run;
                }
                if(elapsed_s == pause_after_s)
                {
                    run.pause_after_index = run.points.size() - 1;
                    time += pause_s;
                }
                time += 1;
                distance_m = std::min(distance_m + speed_mps, total_m);
            }
        }

        std::pair<double, double> position_deg(double distance_m)
        {
            double north_m{0.0};
            double east_m{0.0};
            const double along = std::fmod(distance_m, total_m);
            if(along < route_north_m)
            {
                north_m = along;
            }
            else if(along < route_north_m + route_east_m)
            {
                north_m = route_north_m;
                east_m = along - route_north_m;
            }
            else if(along < (2 * route_north_m) + route_east_m)
            {
                north_m = route_north_m - (along - route_north_m - route_east_m);
                east_m = route_east_m;
            }
            else
            {
                east_m = route_east_m - (along - (2 * route_north_m) - route_east_m);
            }
            return {start_latitude_deg + (north_m / metres_per_degree_latitude),
                    start_longitude_deg + (east_m / metres_per_degree_longitude)};
        }

        std::vector<std::byte> record_payload(const Point & point)
        {
            const auto [latitude_deg, longitude_deg] = position_deg(point.distance_m);
            return concat({little(point.time, 4),
                           signed_little(std::llround(latitude_deg * semicircles_per_degree), 4),
                           signed_little(std::llround(longitude_deg * semicircles_per_degree), 4),
                           scaled(point.distance_m, 100.0, 0.0, 4),
                           scaled(point.speed_mps, 1000.0, 0.0, 4),
                           scaled(point.altitude_m, 5.0, 500.0, 4), little(point.heart_rate_bpm, 1),
                           little(point.cadence_rpm, 1)});
        }

        struct Totals
        {
            std::uint32_t start{};
            std::uint32_t end{};
            double elapsed_s{};
            double timer_s{};
            double distance_m{};
            double max_speed_mps{};
            std::uint8_t avg_heart_rate_bpm{};
            std::uint8_t max_heart_rate_bpm{};
            std::uint8_t avg_cadence_rpm{};
            std::uint16_t ascent_m{};
            std::uint16_t descent_m{};
        };

        Totals totals_of(const Run & run, std::size_t first, std::size_t last)
        {
            const Point & from = run.points.at(first);
            const Point & to = run.points.at(last);
            Totals totals{.start = from.time, .end = to.time};
            totals.elapsed_s = to.time - from.time;
            const bool paused = run.pause_after_index >= first && run.pause_after_index < last;
            totals.timer_s = totals.elapsed_s - (paused ? pause_s : 0.0);
            totals.distance_m = to.distance_m - from.distance_m;
            double heart_rate_sum{0.0};
            double cadence_sum{0.0};
            double climb_m{0.0};
            double drop_m{0.0};
            for(std::size_t index{first}; index <= last; ++index)
            {
                const Point & point = run.points.at(index);
                heart_rate_sum += point.heart_rate_bpm;
                cadence_sum += point.cadence_rpm;
                totals.max_speed_mps = std::max(totals.max_speed_mps, point.speed_mps);
                totals.max_heart_rate_bpm =
                    std::max(totals.max_heart_rate_bpm, point.heart_rate_bpm);
                if(index > first)
                {
                    const double change =
                        hill_m(point.distance_m) - hill_m(run.points.at(index - 1).distance_m);
                    (change > 0.0 ? climb_m : drop_m) += std::abs(change);
                }
            }
            const auto count = static_cast<double>(last - first + 1);
            totals.avg_heart_rate_bpm =
                static_cast<std::uint8_t>(std::lround(heart_rate_sum / count));
            totals.avg_cadence_rpm = static_cast<std::uint8_t>(std::lround(cadence_sum / count));
            totals.ascent_m = static_cast<std::uint16_t>(std::lround(climb_m));
            totals.descent_m = static_cast<std::uint16_t>(std::lround(drop_m));
            return totals;
        }

        std::vector<std::byte> totals_payload(const Totals & totals)
        {
            return concat(
                {little(totals.end, 4), little(totals.start, 4),
                 scaled(totals.elapsed_s, 1000.0, 0.0, 4), scaled(totals.timer_s, 1000.0, 0.0, 4),
                 scaled(totals.distance_m, 100.0, 0.0, 4),
                 scaled(totals.distance_m / totals.timer_s, 1000.0, 0.0, 4),
                 scaled(totals.max_speed_mps, 1000.0, 0.0, 4), little(totals.avg_heart_rate_bpm, 1),
                 little(totals.max_heart_rate_bpm, 1), little(totals.avg_cadence_rpm, 1),
                 little(totals.ascent_m, 2), little(totals.descent_m, 2)});
        }

        std::vector<FieldSpec> lap_fields()
        {
            return {{253, 4, 0x86}, {2, 4, 0x86},   {7, 4, 0x86},   {8, 4, 0x86},
                    {9, 4, 0x86},   {110, 4, 0x86}, {111, 4, 0x86}, {15, 1, 0x02},
                    {16, 1, 0x02},  {17, 1, 0x02},  {21, 2, 0x84},  {22, 2, 0x84},
                    {254, 2, 0x84}, {23, 1, 0x00},  {24, 1, 0x00},  {25, 1, 0x00}};
        }

        std::vector<FieldSpec> session_fields()
        {
            return {{253, 4, 0x86}, {2, 4, 0x86},   {7, 4, 0x86},   {8, 4, 0x86},  {9, 4, 0x86},
                    {124, 4, 0x86}, {125, 4, 0x86}, {16, 1, 0x02},  {17, 1, 0x02}, {18, 1, 0x02},
                    {22, 2, 0x84},  {23, 2, 0x84},  {254, 2, 0x84}, {5, 1, 0x00},  {6, 1, 0x00},
                    {11, 2, 0x84},  {24, 1, 0x02},  {26, 2, 0x84}};
        }

        void add_header_messages(FitBuilder & builder)
        {
            builder
                .definition({.local_type = file_id_type,
                             .global_number = 0,
                             .fields = {{0, 1, 0x00},
                                        {1, 2, 0x84},
                                        {2, 2, 0x84},
                                        {3, 4, 0x8C},
                                        {4, 4, 0x86},
                                        {8, 16, 0x07}}})
                .data(file_id_type,
                      concat({little(4, 1), little(255, 2), little(1, 2), little(serial_number, 4),
                              little(start_time, 4), text("Synthetic Watch", 16)}))
                .definition(
                    {.local_type = device_info_type,
                     .global_number = 23,
                     .fields =
                         {{253, 4, 0x86}, {0, 1, 0x02}, {2, 2, 0x84}, {4, 2, 0x84}, {5, 2, 0x84}}})
                .data(device_info_type, concat({little(start_time, 4), little(0, 1), little(255, 2),
                                                little(1, 2), little(1234, 2)}))
                .definition({.local_type = sport_type,
                             .global_number = 12,
                             .fields = {{0, 1, 0x00}, {1, 1, 0x00}, {3, 16, 0x07}}})
                .data(sport_type, concat({little(1, 1), little(2, 1), text("Run", 16)}))
                .definition({.local_type = event_type,
                             .global_number = 21,
                             .fields = {{253, 4, 0x86}, {0, 1, 0x00}, {1, 1, 0x00}}})
                .definition({.local_type = record_type,
                             .global_number = 20,
                             .fields = {{253, 4, 0x86},
                                        {0, 4, 0x85},
                                        {1, 4, 0x85},
                                        {5, 4, 0x86},
                                        {73, 4, 0x86},
                                        {78, 4, 0x86},
                                        {3, 1, 0x02},
                                        {4, 1, 0x02}}})
                .definition({.local_type = lap_type, .global_number = 19, .fields = lap_fields()})
                .definition(
                    {.local_type = session_type, .global_number = 18, .fields = session_fields()})
                .definition(
                    {.local_type = activity_type,
                     .global_number = 34,
                     .fields = {
                         {253, 4, 0x86}, {0, 4, 0x86}, {1, 2, 0x84}, {2, 1, 0x00}, {5, 4, 0x86}}});
        }

        void add_timer_event(FitBuilder & builder, std::uint32_t time, std::uint8_t type)
        {
            builder.data(event_type, concat({little(time, 4), little(0, 1), little(type, 1)}));
        }
    }

    std::vector<std::byte> morning_run()
    {
        const Run run = generate();
        FitBuilder builder{};
        add_header_messages(builder);
        add_timer_event(builder, start_time, 0);

        std::size_t lap_first{0};
        std::uint16_t lap_index{0};
        for(std::size_t index{0}; index < run.points.size(); ++index)
        {
            const Point & point = run.points.at(index);
            builder.data(record_type, record_payload(point));
            if(index == run.pause_after_index)
            {
                add_timer_event(builder, point.time, 4);
                add_timer_event(builder, point.time + pause_s, 0);
            }
            const bool last_point = index + 1 == run.points.size();
            const bool crosses_lap = !last_point && lap_index + 1U < lap_speeds_mps.size() &&
                                     run.points.at(index + 1).distance_m >= (lap_index + 1) * lap_m;
            if(crosses_lap || last_point)
            {
                const std::uint8_t trigger = last_point ? 7 : 2;
                builder.data(lap_type, concat({totals_payload(totals_of(run, lap_first, index)),
                                               little(lap_index, 2), little(0, 1),
                                               little(trigger, 1), little(1, 1)}));
                lap_first = index;
                ++lap_index;
            }
        }

        const Point & last = run.points.back();
        add_timer_event(builder, last.time, 4);
        const Totals session = totals_of(run, 0, run.points.size() - 1);
        builder.data(session_type,
                     concat({totals_payload(session), little(0, 2), little(1, 1), little(2, 1),
                             little(352, 2), little(32, 1), little(lap_index, 2)}));
        builder.data(activity_type,
                     concat({little(last.time, 4), scaled(session.timer_s, 1000.0, 0.0, 4),
                             little(1, 2), little(0, 1), little(last.time, 4)}));
        return builder.build();
    }
}
