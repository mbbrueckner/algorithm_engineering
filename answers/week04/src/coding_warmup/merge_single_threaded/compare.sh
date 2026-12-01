#!/bin/bash
set -e

#use $CXX if set, else g++-16 on macOS, else g++
if [ -z "$CXX" ]; then
  if [ "$(uname)" = "Darwin" ]; then
    CXX=g++-16
  else
    CXX=g++
  fi
fi

mkdir -p build
"$CXX" -fopenmp -O2 merge_single_threaded.cpp -o build/merge_single_threaded
"$CXX" -fopenmp -O2 merge_parallel.cpp -o build/merge_parallel

echo "#########################################"
echo "Single-threaded:"
./build/merge_single_threaded

echo "#########################################"
echo "Parallel:"
./build/merge_parallel