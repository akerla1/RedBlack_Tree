cmake_minimum_required(VERSION 3.14)
project(RBLeaderboard CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Mjerenja imaju smisla samo s optimizacijom
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(SANITIZE "ASan + UBSan (GCC/Clang)" OFF)
if(SANITIZE)
  add_compile_options(-fsanitize=address,undefined -g)
  link_libraries(-fsanitize=address,undefined)
endif()

include_directories(include)
add_executable(demo src/main.cpp)
add_executable(tests tests/test_rbtree.cpp)
add_executable(bench bench/benchmark.cpp)
add_executable(test_baselines tests/test_baselines.cpp)

enable_testing()
add_test(NAME rbtree COMMAND tests)
add_test(NAME baselines COMMAND test_baselines)
