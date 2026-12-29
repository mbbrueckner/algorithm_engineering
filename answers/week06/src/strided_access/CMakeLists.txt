cmake_minimum_required(VERSION 3.5)
project(strided_access LANGUAGES CXX)

# these compiler flags are not valid for all compilers (not portable!)
set(CMAKE_CXX_FLAGS "-Ofast -std=c++11 -fopenmp -march=native -ffast-math")

# create a variable with all your source files
set(SOURCE_FILES
        strided_access.cpp
        )

# create executable with name pi
add_executable(strided_access ${SOURCE_FILES})
