add_library(jolteon_profile STATIC
    profile.cpp
)
target_include_directories(jolteon_profile PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(jolteon_profile PRIVATE jolteon_warnings)
