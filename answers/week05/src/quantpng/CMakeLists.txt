cmake_minimum_required(VERSION 3.9 FATAL_ERROR)
project(quantpng LANGUAGES CXX C)

# build with optimizations (O3) unless another build type is requested
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_subdirectory(lodepng)
add_subdirectory(quantize)

add_executable(quantpng main.cpp)
target_link_libraries(quantpng PRIVATE lodepng quantize)