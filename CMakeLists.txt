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

# Mod host. The vendored Luau is built as C++ so its errors unwind through ours.
file(GLOB LUAU_SOURCES CONFIGURE_DEPENDS
  ThirdParty/Luau/VM/src/*.cpp ThirdParty/Luau/Compiler/src/*.cpp ThirdParty/Luau/Ast/src/*.cpp
  ThirdParty/Luau/Common/src/*.cpp ThirdParty/Luau/Bytecode/src/*.cpp)
add_library(luau STATIC ${LUAU_SOURCES})
target_include_directories(luau SYSTEM PUBLIC
  ThirdParty/Luau/VM/include ThirdParty/Luau/Compiler/include ThirdParty/Luau/Ast/include
  ThirdParty/Luau/Common/include ThirdParty/Luau/Bytecode/include)
target_include_directories(luau PRIVATE ThirdParty/Luau/VM/src)
add_library(modhost STATIC Source/ModHost/Private/modhost.cpp)
target_include_directories(modhost PUBLIC Source/ModHost/Public)
target_include_directories(modhost SYSTEM PUBLIC ThirdParty/nlohmann)
target_link_libraries(modhost PRIVATE luau)
if(NOT MSVC)
  target_compile_options(modhost PRIVATE -Wall -Wextra -Wshadow -Werror)
endif()
add_executable(mod_tests Tests/mod_tests.cpp)
target_link_libraries(mod_tests PRIVATE modhost)
add_test(NAME mod_tests COMMAND mod_tests ${CMAKE_SOURCE_DIR}/Mods)
add_executable(modcheck Tests/modcheck.cpp)
target_link_libraries(modcheck PRIVATE modhost)
add_test(NAME modcheck COMMAND modcheck ${CMAKE_SOURCE_DIR}/Mods)
