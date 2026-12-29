cmake_minimum_required(VERSION 3.20)

project(
    OPUS0
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(
    OPUS0
    src/main.cpp
    include/opus0/bits.hpp
    include/opus0/types.hpp
    tests/bits_compile_check.cpp
)
