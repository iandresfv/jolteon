find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(jolteon_tests
    fit/base_type_test.cpp
    fit/decoder_test.cpp
    fit/definition_test.cpp
    fit/header_test.cpp
    fit/record_header_test.cpp
    fit/value_test.cpp
    support/byte_reader_test.cpp
    support/crc16_test.cpp
    support/fit_builder.cpp
    support/version_test.cpp
)
target_include_directories(jolteon_tests PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(jolteon_tests PRIVATE
    jolteon_fit
    jolteon_support
    GTest::gtest_main
    jolteon_warnings
)
gtest_discover_tests(jolteon_tests DISCOVERY_MODE PRE_TEST)
