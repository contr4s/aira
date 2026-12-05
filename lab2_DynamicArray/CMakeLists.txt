cmake_minimum_required(VERSION 3.16)

project(dynamic_array LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(dynamic_array INTERFACE)
target_include_directories(dynamic_array INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_features(dynamic_array INTERFACE cxx_std_17)

find_package(GTest CONFIG QUIET)

if (NOT GTest_FOUND)
  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

enable_testing()

add_executable(array_tests tests/array_test.cpp)
target_link_libraries(array_tests PRIVATE dynamic_array GTest::gtest_main)

if (MSVC)
  target_compile_options(array_tests PRIVATE /W4 /utf-8)
else()
  target_compile_options(array_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME array_tests COMMAND array_tests)
