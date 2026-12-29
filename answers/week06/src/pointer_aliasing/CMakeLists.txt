cmake_minimum_required(VERSION 3.5)
project(pointer_aliasing LANGUAGES CXX)

# these compiler flags are not valid for all compilers (not portable!)
set(CMAKE_CXX_FLAGS "-Ofast -std=c++11 -fopenmp -march=native")

# create a variable with all your source files
set(SOURCE_FILES
        pointer_aliasing.cpp
        )

# create executable with name pi
add_executable(pointer_aliasing ${SOURCE_FILES})
