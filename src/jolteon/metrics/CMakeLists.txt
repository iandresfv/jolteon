add_library(jolteon_metrics STATIC
    athlete.cpp
    decoupling.cpp
    efforts.cpp
    intervals.cpp
    load.cpp
    splits.cpp
    totals.cpp
    training_log.cpp
    zones.cpp
)
target_include_directories(jolteon_metrics PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(jolteon_metrics
    PUBLIC jolteon_activity jolteon_support
    PRIVATE jolteon_warnings
)
