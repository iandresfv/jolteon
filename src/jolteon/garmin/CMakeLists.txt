find_package(CURL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(libzip CONFIG REQUIRED)

add_library(jolteon_garmin STATIC
    curl_http_client.cpp
    http.cpp
    personal_api.cpp
    sync.cpp
    unzip.cpp
)
target_include_directories(jolteon_garmin PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(jolteon_garmin
    PUBLIC jolteon_library jolteon_support
    PRIVATE CURL::libcurl libzip::zip nlohmann_json::nlohmann_json jolteon_warnings
)
