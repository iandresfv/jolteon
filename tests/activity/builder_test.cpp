#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "jolteon/activity/activity.h"
#include "jolteon/activity/builder.h"
#include "jolteon/fit/decoder.h"
#include "jolteon/fit/value.h"
#include "jolteon/support/fit_time.h"

#include "activity/message_builder.h"
#include "support/fixtures.h"

using jolteon::activity::Activity;
using jolteon::activity::build;
using jolteon::activity::BuildError;
using jolteon::activity::BuildErrorCode;
using jolteon::activity::describe;
using jolteon::activity::Pause;
using jolteon::fit::Absent;
using jolteon::fit::Array;
using jolteon::fit::Message;
using jolteon::support::from_fit_time;
using jolteon::test::file_of;
using jolteon::test::message;

namespace
{
    constexpr std::uint32_t start{1100000000};

    Message activity_file_id()
    {
        return message(0, {{0, std::uint64_t{4}},
                           {1, std::uint64_t{255}},
                           {2, std::uint64_t{1}},
                           {3, std::uint64_t{12345}},
                           {4, std::uint64_t{start}},
                           {8, std::string{"Synthetic Watch"}}});
    }

    Message record_at(std::uint32_t offset_s, std::uint64_t distance_cm,
                      std::uint64_t heart_rate_bpm)
    {
        return message(
            20, {{253, std::uint64_t{start + offset_s}}, {5, distance_cm}, {3, heart_rate_bpm}});
    }

    Message timer_event(std::uint32_t offset_s, std::uint64_t type)
    {
        return message(21,
                       {{253, std::uint64_t{start + offset_s}}, {0, std::uint64_t{0}}, {1, type}});
    }

    Activity built(std::vector<Message> messages)
    {
        const auto activity = build(file_of(std::move(messages)));
        if(!activity.has_value())
        {
            ADD_FAILURE() << describe(activity.error());
            return {};
        }
        return *activity;
    }
}

TEST(Build, RefusesAFileWithoutFileId)
{
    const auto activity = build(file_of({record_at(0, 0, 120)}));
    ASSERT_FALSE(activity.has_value());
    EXPECT_EQ(activity.error(),
              (BuildError{.code = BuildErrorCode::no_file_id, .file_type = std::nullopt}));
    EXPECT_EQ(describe(activity.error()), "not an activity: the file has no file_id message");
}

TEST(Build, RefusesAFileOfAnotherType)
{
    const auto activity = build(file_of({message(0, {{0, std::uint64_t{6}}})}));
    ASSERT_FALSE(activity.has_value());
    EXPECT_EQ(activity.error(),
              (BuildError{.code = BuildErrorCode::not_an_activity, .file_type = 6}));
    EXPECT_EQ(describe(activity.error()), "not an activity: the file's type is 6");
}

TEST(Build, RefusesAFileThatDoesNotStateItsType)
{
    const auto activity = build(file_of({message(0, {{0, Absent{}}})}));
    ASSERT_FALSE(activity.has_value());
    EXPECT_EQ(describe(activity.error()), "not an activity: the file does not state its type");
}

TEST(Build, ReadsTheDeviceFromFileIdAndTheCreatorDeviceInfo)
{
    const auto activity =
        built({activity_file_id(), message(23, {{0, std::uint64_t{1}}, {5, std::uint64_t{999}}}),
               message(23, {{0, std::uint64_t{0}}, {5, std::uint64_t{1234}}})});
    EXPECT_EQ(activity.device.manufacturer, 255);
    EXPECT_EQ(activity.device.product, 1);
    EXPECT_EQ(activity.device.product_name, "Synthetic Watch");
    EXPECT_EQ(activity.device.serial_number, 12345U);
    EXPECT_DOUBLE_EQ(activity.device.software_version.value_or(0.0), 12.34);
    EXPECT_EQ(activity.time_created, from_fit_time(start));
}

TEST(Build, TurnsRecordsIntoSamplesInPhysicalUnits)
{
    const auto activity = built({activity_file_id(), message(20, {{253, std::uint64_t{start}},
                                                                  {0, std::int64_t{1073741824}},
                                                                  {1, std::int64_t{-536870912}},
                                                                  {78, std::uint64_t{2600}},
                                                                  {5, std::uint64_t{12345}},
                                                                  {73, std::uint64_t{3250}},
                                                                  {3, std::uint64_t{142}},
                                                                  {4, std::uint64_t{85}},
                                                                  {53, std::uint64_t{64}},
                                                                  {7, std::uint64_t{250}},
                                                                  {13, std::int64_t{-3}},
                                                                  {39, std::uint64_t{955}},
                                                                  {41, std::uint64_t{2505}},
                                                                  {85, std::uint64_t{11500}}})});
    ASSERT_EQ(activity.samples.size(), 1U);
    const auto & sample = activity.samples.front();
    EXPECT_EQ(sample.time, from_fit_time(start));
    EXPECT_DOUBLE_EQ(sample.latitude_deg.value_or(0.0), 90.0);
    EXPECT_DOUBLE_EQ(sample.longitude_deg.value_or(0.0), -45.0);
    EXPECT_DOUBLE_EQ(sample.altitude_m.value_or(0.0), 20.0);
    EXPECT_DOUBLE_EQ(sample.distance_m.value_or(0.0), 123.45);
    EXPECT_DOUBLE_EQ(sample.speed_mps.value_or(0.0), 3.25);
    EXPECT_EQ(sample.heart_rate_bpm, 142);
    EXPECT_DOUBLE_EQ(sample.cadence_rpm.value_or(0.0), 85.5);
    EXPECT_EQ(sample.power_w, 250);
    EXPECT_EQ(sample.temperature_c, -3);
    EXPECT_DOUBLE_EQ(sample.vertical_oscillation_mm.value_or(0.0), 95.5);
    EXPECT_DOUBLE_EQ(sample.stance_time_ms.value_or(0.0), 250.5);
    EXPECT_DOUBLE_EQ(sample.step_length_mm.value_or(0.0), 1150.0);
}

TEST(Build, PrefersTheEnhancedSpeedAndAltitude)
{
    const auto activity = built({activity_file_id(), message(20, {{253, std::uint64_t{start}},
                                                                  {6, std::uint64_t{1000}},
                                                                  {73, std::uint64_t{3000}},
                                                                  {2, std::uint64_t{2500}},
                                                                  {78, std::uint64_t{2600}}})});
    ASSERT_EQ(activity.samples.size(), 1U);
    EXPECT_DOUBLE_EQ(activity.samples.front().speed_mps.value_or(0.0), 3.0);
    EXPECT_DOUBLE_EQ(activity.samples.front().altitude_m.value_or(0.0), 20.0);
}

TEST(Build, FallsBackToSpeedAndAltitude)
{
    const auto activity = built({activity_file_id(), message(20, {{253, std::uint64_t{start}},
                                                                  {6, std::uint64_t{1000}},
                                                                  {73, Absent{}},
                                                                  {2, std::uint64_t{2500}}})});
    ASSERT_EQ(activity.samples.size(), 1U);
    EXPECT_DOUBLE_EQ(activity.samples.front().speed_mps.value_or(0.0), 1.0);
    EXPECT_DOUBLE_EQ(activity.samples.front().altitude_m.value_or(0.0), 0.0);
}

TEST(Build, LeavesAMissingSensorEmpty)
{
    const auto activity =
        built({activity_file_id(),
               message(20, {{253, std::uint64_t{start}}, {3, Absent{}}, {5, std::uint64_t{0}}})});
    ASSERT_EQ(activity.samples.size(), 1U);
    const auto & sample = activity.samples.front();
    EXPECT_FALSE(sample.heart_rate_bpm.has_value());
    EXPECT_FALSE(sample.latitude_deg.has_value());
    EXPECT_FALSE(sample.speed_mps.has_value());
    EXPECT_FALSE(sample.cadence_rpm.has_value());
    EXPECT_DOUBLE_EQ(sample.distance_m.value_or(-1.0), 0.0);
}

TEST(Build, SkipsARecordWithoutATimestamp)
{
    const auto activity =
        built({activity_file_id(), message(20, {{5, std::uint64_t{100}}}), record_at(1, 200, 120)});
    ASSERT_EQ(activity.samples.size(), 1U);
    EXPECT_EQ(activity.samples.front().time, from_fit_time(start + 1));
    EXPECT_EQ(activity.message_counts.at(20), 2U);
}

TEST(Build, BuildsPausesFromTimerStopAndStartEvents)
{
    const auto activity =
        built({activity_file_id(), timer_event(0, 0), record_at(0, 0, 120), timer_event(10, 1),
               timer_event(40, 0), record_at(40, 5000, 125), timer_event(50, 4), timer_event(55, 4),
               timer_event(70, 0), timer_event(90, 4)});
    EXPECT_EQ(
        activity.pauses,
        (std::vector{Pause{.from = from_fit_time(start + 10), .to = from_fit_time(start + 40)},
                     Pause{.from = from_fit_time(start + 50), .to = from_fit_time(start + 70)}}));
}

TEST(Build, IgnoresEventsOtherThanTheTimer)
{
    const auto lap_event = message(
        21, {{253, std::uint64_t{start + 10}}, {0, std::uint64_t{9}}, {1, std::uint64_t{1}}});
    const auto activity = built({activity_file_id(), lap_event, timer_event(40, 0)});
    EXPECT_TRUE(activity.pauses.empty());
}

TEST(Build, CollectsBeatToBeatIntervalsInSeconds)
{
    const auto activity =
        built({activity_file_id(),
               message(78, {{0, Array{std::uint64_t{800}, std::uint64_t{810}, Absent{}}}}),
               message(78, {{0, Array{std::uint64_t{795}, Absent{}, Absent{}}}})});
    EXPECT_EQ(activity.rr_intervals_s, (std::vector{0.8, 0.81, 0.795}));
}

TEST(Build, KeepsTheWatchTotalsOfLapsAndSessions)
{
    const auto activity = built({activity_file_id(),
                                 message(19, {{2, std::uint64_t{start}},
                                              {7, std::uint64_t{300500}},
                                              {8, std::uint64_t{290000}},
                                              {9, std::uint64_t{100000}},
                                              {13, std::uint64_t{3000}},
                                              {110, std::uint64_t{3448}},
                                              {15, std::uint64_t{150}},
                                              {16, std::uint64_t{171}},
                                              {21, std::uint64_t{12}},
                                              {23, std::uint64_t{0}},
                                              {24, std::uint64_t{2}}}),
                                 message(18, {{2, std::uint64_t{start}},
                                              {5, std::uint64_t{1}},
                                              {6, std::uint64_t{3}},
                                              {7, std::uint64_t{1500000}},
                                              {9, std::uint64_t{500000}},
                                              {14, std::uint64_t{3333}},
                                              {16, std::uint64_t{148}},
                                              {11, std::uint64_t{420}},
                                              {24, std::uint64_t{32}},
                                              {26, std::uint64_t{5}}})});
    ASSERT_EQ(activity.laps.size(), 1U);
    const auto & lap = activity.laps.front();
    EXPECT_EQ(lap.totals.start_time, from_fit_time(start));
    EXPECT_DOUBLE_EQ(lap.totals.elapsed_s.value_or(0.0), 300.5);
    EXPECT_DOUBLE_EQ(lap.totals.timer_s.value_or(0.0), 290.0);
    EXPECT_DOUBLE_EQ(lap.totals.distance_m.value_or(0.0), 1000.0);
    EXPECT_DOUBLE_EQ(lap.totals.avg_speed_mps.value_or(0.0), 3.448);
    EXPECT_EQ(lap.totals.avg_heart_rate_bpm, 150);
    EXPECT_EQ(lap.totals.max_heart_rate_bpm, 171);
    EXPECT_EQ(lap.totals.ascent_m, 12);
    EXPECT_EQ(lap.intensity, 0);
    EXPECT_EQ(lap.trigger, 2);

    ASSERT_EQ(activity.sessions.size(), 1U);
    const auto & session = activity.sessions.front();
    EXPECT_DOUBLE_EQ(session.totals.elapsed_s.value_or(0.0), 1500.0);
    EXPECT_DOUBLE_EQ(session.totals.distance_m.value_or(0.0), 5000.0);
    EXPECT_DOUBLE_EQ(session.totals.avg_speed_mps.value_or(0.0), 3.333);
    EXPECT_EQ(session.totals.avg_heart_rate_bpm, 148);
    EXPECT_EQ(session.totals.calories_kcal, 420);
    EXPECT_DOUBLE_EQ(session.training_effect.value_or(0.0), 3.2);
    EXPECT_EQ(session.lap_count, 5);
    EXPECT_EQ(activity.sport, 1);
    EXPECT_EQ(activity.sub_sport, 3);
}

TEST(Build, TakesTheSportFromTheSportMessageWithoutASession)
{
    const auto activity =
        built({activity_file_id(), message(12, {{0, std::uint64_t{1}}, {1, std::uint64_t{1}}})});
    EXPECT_EQ(activity.sport, 1);
    EXPECT_EQ(activity.sub_sport, 1);
}

TEST(Build, StartsAtTheSessionThenTheFirstSampleThenTheFileCreation)
{
    const auto from_session = built(
        {activity_file_id(), record_at(5, 0, 120), message(18, {{2, std::uint64_t{start + 2}}})});
    EXPECT_EQ(from_session.start_time, from_fit_time(start + 2));

    const auto from_sample = built({activity_file_id(), record_at(5, 0, 120)});
    EXPECT_EQ(from_sample.start_time, from_fit_time(start + 5));

    const auto from_file = built({activity_file_id()});
    EXPECT_EQ(from_file.start_time, from_fit_time(start));
}

TEST(Build, TakesTheOffsetFromUtcFromTheActivityMessage)
{
    const auto behind =
        built({activity_file_id(),
               message(34, {{253, std::uint64_t{start}}, {5, std::uint64_t{start - (3 * 3600)}}})});
    EXPECT_EQ(behind.utc_offset, std::chrono::seconds{-3 * 3600});

    const auto without_local =
        built({activity_file_id(), message(34, {{253, std::uint64_t{start}}})});
    EXPECT_FALSE(without_local.utc_offset.has_value());

    const auto implausible = built(
        {activity_file_id(),
         message(34, {{253, std::uint64_t{start}}, {5, std::uint64_t{start + (15 * 3600)}}})});
    EXPECT_FALSE(implausible.utc_offset.has_value());
}

TEST(Build, CountsEveryMessageByNumber)
{
    const auto activity = built({activity_file_id(), record_at(0, 0, 120), record_at(1, 300, 121),
                                 message(0xFF01, {{0, std::uint64_t{1}}})});
    EXPECT_EQ(activity.message_counts,
              (std::map<std::uint16_t, std::size_t>{{0, 1}, {20, 2}, {0xFF01, 1}}));
}

TEST(Build, BuildsAnActivityWithNoHeartRateNoPositionAndNoLaps)
{
    const auto activity = built(
        {activity_file_id(), message(20, {{253, std::uint64_t{start}}, {5, std::uint64_t{0}}}),
         message(20, {{253, std::uint64_t{start + 1}}, {5, std::uint64_t{300}}})});
    EXPECT_EQ(activity.samples.size(), 2U);
    EXPECT_TRUE(activity.laps.empty());
    EXPECT_TRUE(activity.sessions.empty());
    EXPECT_FALSE(activity.sport.has_value());
}

TEST(Build, BuildsTheDecodedMinimalFixture)
{
    const auto fixtures = jolteon::test::fixtures();
    const auto minimal =
        std::ranges::find(fixtures, std::string_view{"minimal.fit"}, &jolteon::test::Fixture::name);
    ASSERT_NE(minimal, fixtures.end());
    const auto files = jolteon::fit::decode(minimal->bytes);
    ASSERT_TRUE(files.has_value());
    const auto activity = build(files->front());
    ASSERT_TRUE(activity.has_value());
    EXPECT_EQ(activity->samples.size(), 3U);
    EXPECT_EQ(activity->device.serial_number, 12345U);
}
