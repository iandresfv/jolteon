add_library(jolteon_activity STATIC
    builder.cpp
    fields.cpp
)
target_include_directories(jolteon_activity PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(jolteon_activity
    PUBLIC jolteon_fit jolteon_profile jolteon_support
    PRIVATE jolteon_warnings
)
