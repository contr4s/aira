cmake_minimum_required(VERSION 3.16)

project(hammurabi LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(hammurabi_core STATIC
  src/ConsoleUI.cpp
  src/Game.cpp
  src/Rules.cpp
  src/SaveGame.cpp
)
target_include_directories(hammurabi_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(hammurabi src/main.cpp)
target_link_libraries(hammurabi PRIVATE hammurabi_core)

if (MSVC)
  target_compile_options(hammurabi_core PRIVATE /W4 /utf-8)
else()
  target_compile_options(hammurabi_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
