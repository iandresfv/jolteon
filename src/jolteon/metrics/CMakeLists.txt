add_library(jolteon_metrics STATIC
    athlete.cpp
    efforts.cpp
    intervals.cpp
    splits.cpp
    totals.cpp
    zones.cpp
)
target_include_directories(jolteon_metrics PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(jolteon_metrics
    PUBLIC jolteon_activity jolteon_support
    PRIVATE jolteon_warnings
)
