find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(jolteon_tests
    support/byte_reader_test.cpp
    support/crc16_test.cpp
    support/version_test.cpp
)
target_include_directories(jolteon_tests PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(jolteon_tests PRIVATE
    jolteon_support
    GTest::gtest_main
    jolteon_warnings
)
gtest_discover_tests(jolteon_tests DISCOVERY_MODE PRE_TEST)
