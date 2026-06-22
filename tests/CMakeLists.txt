find_package(Catch2 CONFIG REQUIRED)

add_executable(loudness-analysis-tests
        BasicTests.cpp
        ${CMAKE_SOURCE_DIR}/src/main/config/Config.cpp
)

target_include_directories(loudness-analysis-tests PRIVATE
        ${CMAKE_SOURCE_DIR}/src/main
)

target_link_libraries(loudness-analysis-tests PRIVATE
        Catch2::Catch2WithMain
        fmt::fmt
        httplib::httplib
        nlohmann_json::nlohmann_json
        tomlplusplus::tomlplusplus
        CURL::libcurl
        SoundTouch::SoundTouch
)

add_test(NAME loudness-analysis-tests COMMAND loudness-analysis-tests)

