find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(jolteon_tests
    support/version_test.cpp
)
target_link_libraries(jolteon_tests PRIVATE
    jolteon_support
    GTest::gtest_main
    jolteon_warnings
)
gtest_discover_tests(jolteon_tests DISCOVERY_MODE PRE_TEST)
