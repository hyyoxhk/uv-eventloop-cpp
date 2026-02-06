cmake_minimum_required(VERSION 3.16)

project(UVLoop
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(UVLOOP_BUILD_EXAMPLE "Build uvloop example" ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUV REQUIRED IMPORTED_TARGET libuv)

add_library(uvloop
    src/eventsource.cpp
    src/eventsourceio.cpp
    src/eventsourcetime.cpp
    src/uvloop.cpp
    src/uvsourcebase.cpp
    src/uvsourcedefer.cpp
    src/uvsourceexit.cpp
    src/uvsourceio.cpp
    src/uvsourcepost.cpp
    src/uvsourcetime.cpp
    src/uveventloop.cpp
)

target_include_directories(uvloop
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(uvloop
    PUBLIC
        PkgConfig::LIBUV
)

target_compile_features(uvloop PUBLIC cxx_std_17)

if (UVLOOP_BUILD_EXAMPLE)
    add_executable(uvloop_example
        example/main.cpp
    )
    target_link_libraries(uvloop_example PRIVATE uvloop)
endif()

