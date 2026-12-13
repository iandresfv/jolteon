#include "jolteon/activity/builder.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <expected>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "jolteon/activity/activity.h"
#include "jolteon/activity/fields.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/profile/profile.h"

namespace jolteon::activity
{
    namespace
    {
        namespace messages = profile::messages;

        constexpr std::uint8_t activity_file_type{4};
        constexpr std::uint8_t creator_device_index{0};

        namespace file_id_field
        {
            constexpr std::uint8_t type{0};
            constexpr std::uint8_t manufacturer{1};
            constexpr std::uint8_t product{2};
            constexpr std::uint8_t serial_number{3};
            constexpr std::uint8_t time_created{4};
            constexpr std::uint8_t product_name{8};
        }

        namespace sport_field
        {
            constexpr std::uint8_t sport{0};
            constexpr std::uint8_t sub_sport{1};
        }

        namespace record_field
        {
            constexpr std::uint8_t position_lat{0};
            constexpr std::uint8_t position_long{1};
            constexpr std::uint8_t altitude{2};
            constexpr std::uint8_t heart_rate{3};
            constexpr std::uint8_t cadence{4};
            constexpr std::uint8_t distance{5};
            constexpr std::uint8_t speed{6};
            constexpr std::uint8_t power{7};
            constexpr std::uint8_t temperature{13};
            constexpr std::uint8_t vertical_oscillation{39};
            constexpr std::uint8_t stance_time_percent{40};
            constexpr std::uint8_t stance_time{41};
            constexpr std::uint8_t fractional_cadence{53};
            constexpr std::uint8_t enhanced_speed{73};
            constexpr std::uint8_t enhanced_altitude{78};
            constexpr std::uint8_t vertical_ratio{83};
            constexpr std::uint8_t stance_time_balance{84};
            constexpr std::uint8_t step_length{85};
            constexpr std::uint8_t enhanced_respiration_rate{108};
        }

        namespace event_field
        {
            constexpr std::uint8_t event{0};
            constexpr std::uint8_t event_type{1};
        }

        namespace event_value
        {
            constexpr std::uint8_t timer{0};
            constexpr std::uint8_t start{0};
            constexpr std::uint8_t stop{1};
            constexpr std::uint8_t stop_all{4};
            constexpr std::uint8_t stop_disable{8};
            constexpr std::uint8_t stop_disable_all{9};
        }

        namespace activity_field
        {
            constexpr std::uint8_t timestamp{253};
            constexpr std::uint8_t local_timestamp{5};
        }

        constexpr std::chrono::hours widest_utc_offset{14};

        namespace device_info_field
        {
            constexpr std::uint8_t device_index{0};
            constexpr std::uint8_t software_version{5};
            constexpr std::uint8_t product_name{27};
        }

        namespace lap_field
        {
            constexpr std::uint8_t intensity{23};
            constexpr std::uint8_t lap_trigger{24};
        }

        namespace session_field
        {
            constexpr std::uint8_t sport{5};
            constexpr std::uint8_t sub_sport{6};
            constexpr std::uint8_t total_training_effect{24};
            constexpr std::uint8_t num_laps{26};
        }

        constexpr std::uint8_t hrv_time_field{0};

        struct TotalsLayout
        {
            std::uint8_t start_time{};
            std::uint8_t elapsed{};
            std::uint8_t timer{};
            std::uint8_t distance{};
            std::uint8_t calories{};
            std::uint8_t avg_speed{};
            std::uint8_t max_speed{};
            std::uint8_t enhanced_avg_speed{};
            std::uint8_t enhanced_max_speed{};
            std::uint8_t avg_heart_rate{};
            std::uint8_t max_heart_rate{};
            std::uint8_t avg_cadence{};
            std::uint8_t max_cadence{};
            std::uint8_t avg_power{};
            std::uint8_t max_power{};
            std::uint8_t ascent{};
            std::uint8_t descent{};
        };

        constexpr TotalsLayout lap_layout{.start_time = 2,
                                          .elapsed = 7,
                                          .timer = 8,
                                          .distance = 9,
                                          .calories = 11,
                                          .avg_speed = 13,
                                          .max_speed = 14,
                                          .enhanced_avg_speed = 110,
                                          .enhanced_max_speed = 111,
                                          .avg_heart_rate = 15,
                                          .max_heart_rate = 16,
                                          .avg_cadence = 17,
                                          .max_cadence = 18,
                                          .avg_power = 19,
                                          .max_power = 20,
                                          .ascent = 21,
                                          .descent = 22};

        constexpr TotalsLayout session_layout{.start_time = 2,
                                              .elapsed = 7,
                                              .timer = 8,
                                              .distance = 9,
                                              .calories = 11,
                                              .avg_speed = 14,
                                              .max_speed = 15,
                                              .enhanced_avg_speed = 124,
                                              .enhanced_max_speed = 125,
                                              .avg_heart_rate = 16,
                                              .max_heart_rate = 17,
                                              .avg_cadence = 18,
                                              .max_cadence = 19,
                                              .avg_power = 20,
                                              .max_power = 21,
                                              .ascent = 22,
                                              .descent = 23};

        std::optional<double> preferred(const fit::Message & message, std::uint8_t first,
                                        std::uint8_t second)
        {
            const auto value = physical_field(message, first);
            return value.has_value() ? value : physical_field(message, second);
        }

        Totals totals_from(const fit::Message & message, const TotalsLayout & layout)
        {
            return Totals{
                .start_time = time_field(message, layout.start_time),
                .elapsed_s = physical_field(message, layout.elapsed),
                .timer_s = physical_field(message, layout.timer),
                .distance_m = physical_field(message, layout.distance),
                .avg_speed_mps = preferred(message, layout.enhanced_avg_speed, layout.avg_speed),
                .max_speed_mps = preferred(message, layout.enhanced_max_speed, layout.max_speed),
                .avg_heart_rate_bpm = narrow_field<std::uint8_t>(message, layout.avg_heart_rate),
                .max_heart_rate_bpm = narrow_field<std::uint8_t>(message, layout.max_heart_rate),
                .avg_cadence_rpm = narrow_field<std::uint8_t>(message, layout.avg_cadence),
                .max_cadence_rpm = narrow_field<std::uint8_t>(message, layout.max_cadence),
                .avg_power_w = narrow_field<std::uint16_t>(message, layout.avg_power),
                .max_power_w = narrow_field<std::uint16_t>(message, layout.max_power),
                .ascent_m = narrow_field<std::uint16_t>(message, layout.ascent),
                .descent_m = narrow_field<std::uint16_t>(message, layout.descent),
                .calories_kcal = narrow_field<std::uint16_t>(message, layout.calories),
            };
        }

        std::optional<double> cadence_from(const fit::Message & record)
        {
            const auto whole = physical_field(record, record_field::cadence);
            if(!whole.has_value())
            {
                return std::nullopt;
            }
            return *whole + physical_field(record, record_field::fractional_cadence).value_or(0.0);
        }

        std::optional<Sample> sample_from(const fit::Message & record)
        {
            const auto time = time_field(record, fit::timestamp_field);
            if(!time.has_value())
            {
                return std::nullopt;
            }
            using namespace record_field;
            return Sample{
                .time = *time,
                .latitude_deg = degrees_field(record, position_lat),
                .longitude_deg = degrees_field(record, position_long),
                .altitude_m = preferred(record, enhanced_altitude, altitude),
                .distance_m = physical_field(record, distance),
                .speed_mps = preferred(record, enhanced_speed, speed),
                .heart_rate_bpm = narrow_field<std::uint8_t>(record, heart_rate),
                .cadence_rpm = cadence_from(record),
                .power_w = narrow_field<std::uint16_t>(record, power),
                .temperature_c = narrow_field<std::int8_t>(record, temperature),
                .vertical_oscillation_mm = physical_field(record, vertical_oscillation),
                .stance_time_ms = physical_field(record, stance_time),
                .stance_time_percent = physical_field(record, stance_time_percent),
                .stance_time_balance_percent = physical_field(record, stance_time_balance),
                .vertical_ratio_percent = physical_field(record, vertical_ratio),
                .step_length_mm = physical_field(record, step_length),
                .respiration_rate_per_min = physical_field(record, enhanced_respiration_rate),
            };
        }

        Lap lap_from(const fit::Message & message)
        {
            return Lap{
                .totals = totals_from(message, lap_layout),
                .intensity = narrow_field<std::uint8_t>(message, lap_field::intensity),
                .trigger = narrow_field<std::uint8_t>(message, lap_field::lap_trigger),
            };
        }

        Session session_from(const fit::Message & message)
        {
            return Session{
                .totals = totals_from(message, session_layout),
                .sport = narrow_field<std::uint8_t>(message, session_field::sport),
                .sub_sport = narrow_field<std::uint8_t>(message, session_field::sub_sport),
                .training_effect = physical_field(message, session_field::total_training_effect),
                .lap_count = narrow_field<std::uint16_t>(message, session_field::num_laps),
            };
        }

        Device device_from(const fit::Message & file_id)
        {
            return Device{
                .manufacturer = narrow_field<std::uint16_t>(file_id, file_id_field::manufacturer),
                .product = narrow_field<std::uint16_t>(file_id, file_id_field::product),
                .product_name = text_field(file_id, file_id_field::product_name),
                .software_version = std::nullopt,
                .serial_number = narrow_field<std::uint32_t>(file_id, file_id_field::serial_number),
            };
        }

        void add_creator_details(Device & device, const fit::Message & device_info)
        {
            if(integer_field(device_info, device_info_field::device_index) != creator_device_index)
            {
                return;
            }
            if(!device.software_version.has_value())
            {
                device.software_version =
                    physical_field(device_info, device_info_field::software_version);
            }
            if(!device.product_name.has_value())
            {
                device.product_name = text_field(device_info, device_info_field::product_name);
            }
        }

        bool is_stop(std::uint8_t event_type)
        {
            using namespace event_value;
            return event_type == stop || event_type == stop_all || event_type == stop_disable ||
                   event_type == stop_disable_all;
        }

        class PauseTracker
        {
        public:
            void add(const fit::Message & event)
            {
                if(integer_field(event, event_field::event) != event_value::timer)
                {
                    return;
                }
                const auto time = time_field(event, fit::timestamp_field);
                const auto type = narrow_field<std::uint8_t>(event, event_field::event_type);
                if(!time.has_value() || !type.has_value())
                {
                    return;
                }
                if(is_stop(*type))
                {
                    stopped_at = stopped_at.value_or(*time);
                }
                else if(*type == event_value::start)
                {
                    if(stopped_at.has_value() && *time > *stopped_at)
                    {
                        pauses.push_back(Pause{.from = *stopped_at, .to = *time});
                    }
                    stopped_at.reset();
                }
            }

            [[nodiscard]] std::vector<Pause> result() const
            {
                return pauses;
            }

        private:
            std::optional<std::chrono::sys_seconds> stopped_at{};
            std::vector<Pause> pauses{};
        };

        std::optional<std::chrono::seconds> utc_offset_from(const fit::Message & message)
        {
            const auto utc = integer_field(message, activity_field::timestamp);
            const auto local = integer_field(message, activity_field::local_timestamp);
            if(!utc.has_value() || !local.has_value())
            {
                return std::nullopt;
            }
            const std::chrono::seconds offset{*local - *utc};
            if(std::chrono::abs(offset) > widest_utc_offset)
            {
                return std::nullopt;
            }
            return offset;
        }

        std::optional<std::chrono::sys_seconds> start_of(const Activity & activity)
        {
            if(!activity.sessions.empty() &&
               activity.sessions.front().totals.start_time.has_value())
            {
                return activity.sessions.front().totals.start_time;
            }
            if(!activity.samples.empty())
            {
                return activity.samples.front().time;
            }
            return activity.time_created;
        }

        std::optional<std::uint8_t> session_or(const Activity & activity,
                                               std::optional<std::uint8_t> Session::* member,
                                               std::optional<std::uint8_t> fallback)
        {
            if(activity.sessions.empty() || !(activity.sessions.front().*member).has_value())
            {
                return fallback;
            }
            return activity.sessions.front().*member;
        }

        const fit::Message * first_of(const fit::File & file, std::uint16_t global_number)
        {
            const auto found =
                std::ranges::find(file.messages, global_number, &fit::Message::global_number);
            return found == file.messages.end() ? nullptr : &*found;
        }
    }

    std::string describe(const BuildError & error)
    {
        switch(error.code)
        {
        case BuildErrorCode::no_file_id:
            return "not an activity: the file has no file_id message";
        case BuildErrorCode::not_an_activity:
            if(error.file_type.has_value())
            {
                return std::format("not an activity: the file's type is {}", *error.file_type);
            }
            return "not an activity: the file does not state its type";
        }
        return "not an activity";
    }

    std::expected<Activity, BuildError> build(const fit::File & file)
    {
        const fit::Message * const file_id = first_of(file, messages::file_id);
        if(file_id == nullptr)
        {
            return std::unexpected{
                BuildError{.code = BuildErrorCode::no_file_id, .file_type = std::nullopt}};
        }
        const auto file_type = narrow_field<std::uint8_t>(*file_id, file_id_field::type);
        if(file_type != activity_file_type)
        {
            return std::unexpected{
                BuildError{.code = BuildErrorCode::not_an_activity, .file_type = file_type}};
        }

        Activity activity{};
        activity.device = device_from(*file_id);
        activity.time_created = time_field(*file_id, file_id_field::time_created);
        PauseTracker pauses{};
        std::optional<std::uint8_t> sport_message_sport{};
        std::optional<std::uint8_t> sport_message_sub_sport{};

        for(const fit::Message & message : file.messages)
        {
            ++activity.message_counts[message.global_number];
            switch(message.global_number)
            {
            case messages::record:
                if(auto sample = sample_from(message); sample.has_value())
                {
                    activity.samples.push_back(*sample);
                }
                break;
            case messages::lap:
                activity.laps.push_back(lap_from(message));
                break;
            case messages::session:
                activity.sessions.push_back(session_from(message));
                break;
            case messages::event:
                pauses.add(message);
                break;
            case messages::hrv:
                std::ranges::copy(physical_elements(message, hrv_time_field),
                                  std::back_inserter(activity.rr_intervals_s));
                break;
            case messages::device_info:
                add_creator_details(activity.device, message);
                break;
            case messages::activity:
                activity.utc_offset = utc_offset_from(message);
                break;
            case messages::sport:
                sport_message_sport = narrow_field<std::uint8_t>(message, sport_field::sport);
                sport_message_sub_sport =
                    narrow_field<std::uint8_t>(message, sport_field::sub_sport);
                break;
            default:
                break;
            }
        }

        activity.pauses = pauses.result();
        activity.sport = session_or(activity, &Session::sport, sport_message_sport);
        activity.sub_sport = session_or(activity, &Session::sub_sport, sport_message_sub_sport);
        activity.start_time = start_of(activity);
        return activity;
    }
}
