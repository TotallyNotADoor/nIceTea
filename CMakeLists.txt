cmake_minimum_required(VERSION 3.22)
project(nicetea CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(raylib)
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/nlohmann_json/include"
)

add_library(nicetea STATIC
    nicetea.h
    nicetea.cpp
)
add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)

target_link_libraries(nicetea PUBLIC
    raylib
    nlohmann_json::nlohmann_json
)

target_include_directories(nicetea PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
