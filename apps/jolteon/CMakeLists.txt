find_package(CLI11 CONFIG REQUIRED)

add_library(jolteon_cli STATIC
    cli/cells.cpp
    cli/check.cpp
    cli/dump.cpp
    cli/info.cpp
    cli/laps.cpp
    cli/load.cpp
    cli/named_value.cpp
    cli/records.cpp
)
target_include_directories(jolteon_cli PUBLIC ${PROJECT_SOURCE_DIR}/apps)
target_link_libraries(jolteon_cli
    PUBLIC jolteon_activity jolteon_fit jolteon_library jolteon_profile
    PRIVATE jolteon_warnings
)

add_executable(jolteon
    main.cpp
)
target_link_libraries(jolteon PRIVATE
    jolteon_cli
    jolteon_support
    CLI11::CLI11
    jolteon_warnings
)
