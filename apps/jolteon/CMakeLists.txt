find_package(CLI11 CONFIG REQUIRED)

add_executable(jolteon
    main.cpp
)
target_link_libraries(jolteon PRIVATE
    jolteon_support
    CLI11::CLI11
    jolteon_warnings
)
