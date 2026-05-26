cmake_minimum_required(VERSION 4.2)
project(loudness-analysis)

set(CMAKE_CXX_STANDARD 23)

add_executable(
        loudness-analysis src/main/main.cpp
        src/main/dependencies/httplib.h
        src/main/controllers/AnalysisController.cpp
        src/main/dependencies/toml.hpp
        src/main/config/Config.cpp
        src/main/config/Config.h
        src/main/dependencies/spring.h
        src/main/dependencies/json.hpp
        src/main/controllers/DevelopmentController.cpp
)

file(GLOB_RECURSE RESOURCE_FILES "src/main/resources/*")
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/src/resources DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

add_custom_target(CopyResources ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/src/main/resources
        $<TARGET_FILE_DIR:loudness-analysis>
        DEPENDS ${RESOURCE_FILES}
)

add_dependencies(loudness-analysis CopyResources)