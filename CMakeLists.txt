cmake_minimum_required(VERSION 3.16)
project(memory_allocator_cache_study LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(memory_bench src/benchmark.cpp)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(memory_bench PRIVATE -O3 -march=native -Wall -Wextra -Wpedantic)
endif()
