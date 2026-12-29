cmake_minimum_required(VERSION 3.14)
project(RBLeaderboard CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(SANITIZE "ASan + UBSan (GCC/Clang)" OFF)
if(SANITIZE)
  add_compile_options(-fsanitize=address,undefined -g)
  link_libraries(-fsanitize=address,undefined)
endif()

include_directories(include)
add_executable(demo src/main.cpp)
add_executable(tests tests/test_rbtree.cpp)
add_executable(bench bench/benchmark.cpp)

enable_testing()
add_test(NAME rbtree COMMAND tests)
