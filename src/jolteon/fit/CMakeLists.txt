add_library(jolteon_fit STATIC
    base_type.cpp
    decode_error.cpp
    decoder.cpp
    definition.cpp
    header.cpp
    record_header.cpp
    value.cpp
)
target_link_libraries(jolteon_fit
    PUBLIC jolteon_support
    PRIVATE jolteon_warnings
)
