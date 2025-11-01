cmake_minimum_required(VERSION 3.15)
project(lob_sim CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(BUILD_BENCHMARK "Build benchmark" ON)
option(BUILD_TESTS "Build tests" ON)
option(BUILD_PYBIND "Build Python bindings" OFF)

# Find pybind11
if(BUILD_PYBIND)
    find_package(pybind11 QUIET)
    if(NOT pybind11_FOUND)
        message(WARNING "pybind11 not found, Python bindings disabled")
        set(BUILD_PYBIND OFF)
    endif()
endif()

# Library (header-only)
add_library(lob_core INTERFACE)

target_include_directories(lob_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Benchmark
if(BUILD_BENCHMARK)
    add_executable(replay_benchmark bench/replay_benchmark.cpp)
    target_link_libraries(replay_benchmark lob_core)
endif()

# Tests
if(BUILD_TESTS)
    add_executable(test_book tests/test_book.cpp)
    target_include_directories(test_book PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )
    target_link_libraries(test_book lob_core)
    target_compile_definitions(test_book PRIVATE DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN)
endif()

# Python bindings
if(BUILD_PYBIND)
    pybind11_add_module(lob_core bindings/pybind_module.cpp)
    target_link_libraries(lob_core PRIVATE lob_core)
    target_include_directories(lob_core PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
endif()

