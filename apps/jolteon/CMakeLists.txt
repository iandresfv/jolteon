find_package(CLI11 CONFIG REQUIRED)

add_library(jolteon_cli STATIC
    cli/athlete.cpp
    cli/best.cpp
    cli/cells.cpp
    cli/check.cpp
    cli/dump.cpp
    cli/info.cpp
    cli/laps.cpp
    cli/named_value.cpp
    cli/records.cpp
    cli/splits.cpp
    cli/summary.cpp
    cli/sync.cpp
    cli/training_log.cpp
    cli/zones.cpp
)
target_include_directories(jolteon_cli PUBLIC ${PROJECT_SOURCE_DIR}/apps)
target_link_libraries(jolteon_cli
    PUBLIC jolteon_activity jolteon_fit jolteon_garmin jolteon_library jolteon_metrics jolteon_profile jolteon_support
    PRIVATE jolteon_warnings
)

add_executable(jolteon
    main.cpp
)
target_link_libraries(jolteon PRIVATE
    jolteon_cli
    jolteon_garmin
    jolteon_support
    CLI11::CLI11
    jolteon_warnings
)
