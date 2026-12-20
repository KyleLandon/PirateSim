cmake_minimum_required(VERSION 3.16)
project(PirateSimulatorMarine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(marine
  Source/Marine/src/boat_definition.cpp
  Source/Marine/src/json.cpp
  Source/Marine/src/sea_definition.cpp
  Source/Marine/src/unreal_boundary.cpp
  Source/Marine/src/waves.cpp
  Source/Marine/src/wind.cpp
)
target_include_directories(marine PUBLIC Source/Marine/include)
target_compile_options(marine PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(marine_tests
  Tests/Marine/test_main.cpp
)
target_link_libraries(marine_tests PRIVATE marine)
target_compile_definitions(marine_tests PRIVATE
  MARINE_CONFIG_DIR="${CMAKE_SOURCE_DIR}/Config"
)
target_compile_options(marine_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
add_test(NAME marine_tests COMMAND marine_tests)
