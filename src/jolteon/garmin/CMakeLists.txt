find_package(CURL REQUIRED)

add_library(jolteon_garmin STATIC
    curl_http_client.cpp
    http.cpp
)
target_include_directories(jolteon_garmin PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(jolteon_garmin
    PUBLIC jolteon_library jolteon_support
    PRIVATE CURL::libcurl jolteon_warnings
)
