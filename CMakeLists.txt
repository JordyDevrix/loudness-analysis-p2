cmake_minimum_required(VERSION 4.2)
project(loudness-analysis)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

execute_process(
        COMMAND git describe --tags --always
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE APP_VERSION
        OUTPUT_STRIP_TRAILING_WHITESPACE
)

find_package(fmt CONFIG REQUIRED)
find_package(httplib CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(tomlplusplus CONFIG REQUIRED)
find_package(CURL CONFIG REQUIRED)
find_package(SoundTouch CONFIG REQUIRED)

add_executable(
        loudness-analysis src/main/main.cpp
        src/main/controllers/AnalysisController.cpp
        src/main/config/Config.cpp
        src/main/dependencies/spring.h
        src/main/controllers/DevelopmentController.cpp
        src/main/services/moodAnalysisService.h
        src/main/services/FFmpegService.h
        src/main/services/BPMService.h
        src/main/controllers/MetricsController.cpp
)
set(RESOURCE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/resources")
set(RESOURCE_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/resources")

target_link_libraries(loudness-analysis PRIVATE
        fmt::fmt
        httplib::httplib
        nlohmann_json::nlohmann_json
        tomlplusplus::tomlplusplus
        CURL::libcurl
        SoundTouch::SoundTouch
)

target_compile_definitions(loudness-analysis PRIVATE
        SPROUT_SOURCE_RES_DIR="${RESOURCE_SOURCE_DIR}"
        SPROUT_BINARY_RES_DIR="${RESOURCE_BINARY_DIR}"
        APP_VERSION="${APP_VERSION}"
)

add_custom_command(TARGET loudness-analysis POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${RESOURCE_SOURCE_DIR}"
        "${RESOURCE_BINARY_DIR}"
)

if (BUILD_TESTING)
    add_subdirectory(tests)
endif()

