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
pkg_check_modules(LIBUV REQUIRED IMPORTED_TARGET libuv>=1.27.0)

add_library(uvloop
    src/EventSource.cpp
    src/EventSourceAsync.cpp
    src/EventSourceIO.cpp
    src/EventSourceTime.cpp
    src/UVLoop.cpp
    src/UVSourceBase.cpp
    src/UVSourceAsync.cpp
    src/UVSourceDefer.cpp
    src/UVSourceExit.cpp
    src/UVSourceIO.cpp
    src/UVSourcePost.cpp
    src/UVSourceTime.cpp
    src/UVSourceTcpClient.cpp
    src/UVSourceTcpConnection.cpp
    src/UVSourceTcpServer.cpp
    src/UVSourceUdpBase.cpp
    src/UVSourceUdpClient.cpp
    src/UVSourceUdpServer.cpp
    src/UVEventLoop.cpp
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

    add_executable(uvloop_tcp_server
        example/tcp_server.cpp
    )
    target_link_libraries(uvloop_tcp_server PRIVATE uvloop)

    add_executable(uvloop_tcp_client
        example/tcp_client.cpp
    )
    target_link_libraries(uvloop_tcp_client PRIVATE uvloop)

    add_executable(uvloop_udp_server example/udp_server.cpp)
    target_link_libraries(uvloop_udp_server PRIVATE uvloop)

    add_executable(uvloop_udp_client example/udp_client.cpp)
    target_link_libraries(uvloop_udp_client PRIVATE uvloop)
endif()

if (CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if (BUILD_TESTING)
        add_executable(uvloop_tcp_test tests/tcp.cpp)
        target_link_libraries(uvloop_tcp_test PRIVATE uvloop)
        add_test(NAME tcp COMMAND uvloop_tcp_test)
        set_tests_properties(tcp PROPERTIES TIMEOUT 10)

        add_executable(uvloop_udp_test tests/udp.cpp)
        target_link_libraries(uvloop_udp_test PRIVATE uvloop)
        add_test(NAME udp COMMAND uvloop_udp_test)
        set_tests_properties(udp PROPERTIES TIMEOUT 10)
    endif()
endif()

