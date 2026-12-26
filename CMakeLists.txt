# Standalone build of the sailing core. Unreal does not use this file.
cmake_minimum_required(VERSION 3.16)
project(PirateSimMarine LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(marine STATIC
  Source/Marine/Private/sailing.cpp
  Source/Marine/Private/unreal_boundary.cpp
  Source/Marine/Private/waves.cpp
  Source/Marine/Private/wind.cpp)
target_include_directories(marine PUBLIC Source/Marine/Public)
if(MSVC)
  target_compile_options(marine PRIVATE /W4)
else()
  target_compile_options(marine PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
endif()

add_executable(sailing_tests Tests/sailing_tests.cpp)
target_link_libraries(sailing_tests PRIVATE marine)
add_executable(polar Tests/polar.cpp)
target_link_libraries(polar PRIVATE marine)
enable_testing()
add_test(NAME sailing_tests COMMAND sailing_tests)
