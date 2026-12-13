add_library(jolteon_support STATIC
    byte_reader.cpp
    config.cpp
    crc16.cpp
    fit_time.cpp
    table.cpp
    units.cpp
    version.cpp
)
target_include_directories(jolteon_support PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(jolteon_support PRIVATE JOLTEON_VERSION="${PROJECT_VERSION}")
target_link_libraries(jolteon_support PRIVATE jolteon_warnings)
