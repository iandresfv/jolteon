add_library(jolteon_fit STATIC
    decode_error.cpp
    header.cpp
)
target_link_libraries(jolteon_fit
    PUBLIC jolteon_support
    PRIVATE jolteon_warnings
)
