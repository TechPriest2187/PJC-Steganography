cmake_minimum_required(VERSION 3.30)

project(PJC)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)

FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt
        GIT_TAG 11.1.4
)

FetchContent_MakeAvailable(fmt)

add_executable(PJC main.cpp
        I.h
        E.h
        D.h
        C.h
)
add_executable(PJC1 main1.cpp)
add_executable(PJC2 test.cpp)

find_package(ZLIB REQUIRED)
target_link_libraries(PJC1 PRIVATE ZLIB::ZLIB)

target_link_libraries(PJC fmt)
target_link_libraries(PJC2 fmt)

