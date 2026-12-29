cmake_minimum_required(VERSION 3.5)
project(soa_vs_aos LANGUAGES CXX)

# these compiler flags are not valid for all compilers (not portable!)
set(CMAKE_CXX_FLAGS "-Ofast -std=c++11 -fopenmp -march=native -ffast-math")

# create a variable with all your source files
set(SOURCE_FILES
        soa_vs_aos.cpp
        )

# create executable with name pi
add_executable(soa_vs_aos ${SOURCE_FILES})
