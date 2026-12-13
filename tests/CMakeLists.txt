find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(jolteon_tests
    activity/builder_test.cpp
    activity/fields_test.cpp
    cli/athlete_test.cpp
    cli/best_test.cpp
    cli/check_test.cpp
    cli/dump_test.cpp
    cli/info_test.cpp
    cli/laps_test.cpp
    cli/named_value_test.cpp
    cli/records_test.cpp
    cli/splits_test.cpp
    cli/summary_test.cpp
    cli/sync_test.cpp
    cli/training_log_test.cpp
    cli/zones_test.cpp
    fit/base_type_test.cpp
    fit/decode_error_test.cpp
    fit/decoder_test.cpp
    fit/definition_test.cpp
    fit/header_test.cpp
    fit/record_header_test.cpp
    fit/value_test.cpp
    example_test.cpp
    fixtures_test.cpp
    garmin/curl_http_client_test.cpp
    garmin/personal_api_test.cpp
    garmin/sync_test.cpp
    garmin/unzip_test.cpp
    library/activity_library_test.cpp
    library/find_activities_test.cpp
    library/read_activity_test.cpp
    library/read_file_test.cpp
    metrics/athlete_test.cpp
    metrics/decoupling_test.cpp
    metrics/efforts_test.cpp
    metrics/intervals_test.cpp
    metrics/load_test.cpp
    metrics/splits_test.cpp
    metrics/totals_test.cpp
    metrics/training_log_test.cpp
    metrics/zones_test.cpp
    profile/profile_test.cpp
    support/byte_reader_test.cpp
    support/config_test.cpp
    support/crc16_test.cpp
    support/fit_time_test.cpp
    support/table_test.cpp
    support/units_test.cpp
    support/example.cpp
    support/fit_builder.cpp
    support/fixtures.cpp
    support/version_test.cpp
)
target_include_directories(jolteon_tests PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(jolteon_tests PRIVATE
    JOLTEON_FIXTURES_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures"
    JOLTEON_EXAMPLES_DIR="${PROJECT_SOURCE_DIR}/examples"
)
target_link_libraries(jolteon_tests PRIVATE
    jolteon_activity
    jolteon_cli
    jolteon_fit
    jolteon_garmin
    jolteon_library
    jolteon_metrics
    jolteon_profile
    jolteon_support
    GTest::gtest_main
    jolteon_warnings
)
gtest_discover_tests(jolteon_tests DISCOVERY_MODE PRE_TEST)

add_executable(make_example
    tools/make_example.cpp
    support/example.cpp
    support/fit_builder.cpp
)
target_include_directories(make_example PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(make_example PRIVATE
    jolteon_support
    jolteon_warnings
)

add_executable(make_fixtures
    tools/make_fixtures.cpp
    support/fit_builder.cpp
    support/fixtures.cpp
)
target_include_directories(make_fixtures PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(make_fixtures PRIVATE
    jolteon_support
    jolteon_warnings
)

find_program(JOLTEON_REFERENCE_PYTHON python NAMES python3 PATHS /opt/reference/bin NO_DEFAULT_PATH)
if(JOLTEON_REFERENCE_PYTHON)
    file(GLOB JOLTEON_FIXTURE_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/*.fit)
    add_test(NAME ReferenceDecoder.AgreesOnEveryFixture
        COMMAND ${PROJECT_SOURCE_DIR}/tools/reference_check.sh $<TARGET_FILE:jolteon>
                ${JOLTEON_REFERENCE_PYTHON} ${JOLTEON_FIXTURE_FILES}
    )
endif()
