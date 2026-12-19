cmake_minimum_required(VERSION 3.9 FATAL_ERROR)
project(fizzbuzz LANGUAGES CXX)

add_subdirectory(catch)
add_subdirectory(fizzbuzz)

add_executable(fizzbuzz_test catch_tests_fizzbuzz.cpp catch_main.cpp)
target_link_libraries(fizzbuzz_test PRIVATE catch fizzbuzz)

enable_testing()
add_test(NAME fizzbuzz_test COMMAND fizzbuzz_test)
