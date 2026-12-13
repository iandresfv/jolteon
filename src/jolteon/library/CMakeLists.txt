add_library(jolteon_library STATIC
    activity_library.cpp
    find_activities.cpp
    read_activity.cpp
    read_file.cpp
)
target_include_directories(jolteon_library PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(jolteon_library
    PUBLIC jolteon_activity jolteon_fit
    PRIVATE jolteon_warnings
)
