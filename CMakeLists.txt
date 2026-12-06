cmake_minimum_required(VERSION 3.16)
project(GcdPeakApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)

add_executable(gcdapp main.cpp mainwindow.cpp mainwindow.h core.cpp core.h)
target_link_libraries(gcdapp PRIVATE Qt6::Widgets Qt6::Charts)

# core.cpp holds the two GCD functions and the benchmark. Turn OFF optimization for it,
# otherwise the compiler converts the recursive function into a loop (both would be identical).
set_source_files_properties(core.cpp PROPERTIES
    COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/Od,-O0>")
