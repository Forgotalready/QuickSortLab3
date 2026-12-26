cmake_minimum_required(VERSION 3.20)
project(hybrid_sort LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# default build type: no -D flags needed on the command line
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# header-only algorithm, now living in src/
add_library(hybrid_sort INTERFACE)
target_include_directories(hybrid_sort INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(hybrid_sort INTERFACE cxx_std_20)

add_executable(sort_demo src/main.cpp)
target_link_libraries(sort_demo PRIVATE hybrid_sort)

include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.17.0)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(sort_tests
  tests/primitive_types_tests.cpp
  tests/complex_types_tests.cpp)
target_link_libraries(sort_tests PRIVATE hybrid_sort GTest::gtest_main)
target_compile_options(sort_tests PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
  $<$<CXX_COMPILER_ID:MSVC>:/W4>)

enable_testing()
include(GoogleTest)
gtest_discover_tests(sort_tests)