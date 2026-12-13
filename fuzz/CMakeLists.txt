add_library(jolteon_decode_fuzz OBJECT
    decode_fuzz.cpp
)
target_link_libraries(jolteon_decode_fuzz
    PUBLIC jolteon_fit
    PRIVATE jolteon_warnings
)

if(JOLTEON_FUZZ)
    add_executable(decode_fuzz)
    target_link_libraries(decode_fuzz PRIVATE jolteon_decode_fuzz)
    target_link_options(decode_fuzz PRIVATE -fsanitize=fuzzer)
endif()
