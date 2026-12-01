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
"$CXX" -fopenmp -O2 merge_sort.cpp -o build/merge_sort

results=""

for i in 8 16 32 64; do
  for t in 1000 5000 10000 50000; do
    for h in 2048 4096 8192 16384; do
      echo "insert=$i task=$t heap=$h"
      time=$(./build/merge_sort "$i" "$t" "$h" fast)
      echo "$time seconds"
      results+="$time insert=$i task=$t heap=$h"$'\n'
    done
  done
done

# get smallest run time (sort and take first)
read -r best_time best_params <<< "$(printf '%s' "$results" | sort -g | head -n 1)"

echo
echo "fastest: $best_params ($best_time seconds)"