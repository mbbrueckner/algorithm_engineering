# Week 5 exam assignments

## Task 01

>The program in quantpng.zip uses a Makefile for compilation. 
>Add three CMakeLists.txt so that the program can be built with CMake.
>You can also restructure the code files by saving them in new subfolders

See `src/quantpng/*`.
The three `CMakeLists.txt` do the following:

- `lodepng/CMakeLists.txt`: builds the static library `lodepng`
- `quantize/CMakeLists.txt`: builds the static library `quantize` and links OpenMP via `find_package(OpenMP)`, which replaces the `-fopenmp` flag from the Makefile
- `CMakeLists.txt`: adds both subfolders, builds the executable `quantpng` from `main.cpp` and links both libraries

Both libraries export their header folder with `target_include_directories(... PUBLIC ...)`, so `main.cpp` can include `lodepng.h` and `libimagequant.h` without a path.

If no build type is given, `Release` is used, so the program is always compiled with optimizations (`-O3` with GCC instead of `-O2` in the Makefile).

## Task 02

>Create a static library that computes fizzbuzz. Test this static library using Catch2.
>Test this static library using Catch2.

See `src/fizzbuzz/*`.

- `fizzbuzz/`: the static library `fizzbuzz`
- `catch/`: the single header of Catch2 (v2.13.10) as an `INTERFACE` library, because it is header-only and there is nothing to compile
- `CMakeLists.txt`: builds the executable `fizzbuzz_test` from `catch_main.cpp` and `catch_tests_fizzbuzz.cpp`, links both libraries and registers it as a test for `ctest`
