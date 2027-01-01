cmake_minimum_required(VERSION 3.20)

project(
    OPUS0
    VERSION 0.1.0
    LANGUAGES CXX
)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(
    OPUS0
    src/main.cpp
)
target_include_directories(
    OPUS0
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(BUILD_TESTING)
    add_executable(
        bits_compile_check
        tests/bits_compile_check.cpp
    )
    target_include_directories(
        bits_compile_check
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    find_package(GTest REQUIRED)
    add_executable(
        bits_test
        tests/bits_test.cpp
    )
    target_include_directories(
        bits_test
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(
        bits_test
        PRIVATE
        GTest::gtest_main
    )
    add_test(
        NAME bits_test
        COMMAND bits_test
    )
endif()
