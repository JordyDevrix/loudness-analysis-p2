cmake_minimum_required(VERSION 4.2)
project(loudness-analysis)

set(CMAKE_CXX_STANDARD 23)

add_executable(loudness-analysis main.cpp
        dependencies/httplib.h
        controllers/HomeController.cpp
        controllers/HomeController.h
        controllers/AnalysisController.cpp
        controllers/AnalysisController.h)