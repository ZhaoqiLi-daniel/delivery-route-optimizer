# Cross-platform build (Visual Studio, GCC, Clang).
#   cmake -S . -B build
#   cmake --build build --config Release
#   ctest --test-dir build -C Release --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(DeliveryRouteOptimizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4 /EHsc)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(route_core STATIC
  src/location.cpp src/distance.cpp src/route.cpp
  src/nearest_neighbor.cpp src/two_opt.cpp src/app.cpp)
target_include_directories(route_core PUBLIC src)

add_executable(route_optimizer src/main.cpp)
target_link_libraries(route_optimizer PRIVATE route_core)

foreach(tool unit_tests square)
  add_executable(${tool} tests/${tool}.cpp)
  target_link_libraries(${tool} PRIVATE route_core)
endforeach()
foreach(tool batch exact_check)
  add_executable(${tool} experiments/${tool}.cpp)
  target_link_libraries(${tool} PRIVATE route_core)
endforeach()

enable_testing()
add_test(NAME unit_tests COMMAND unit_tests WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME unit_square COMMAND square WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  add_test(NAME cli_tests
           COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/run_tests.py $<TARGET_FILE:route_optimizer>
           WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  add_test(NAME integration_tests
           COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/integration.py $<TARGET_FILE:route_optimizer>
           WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()
