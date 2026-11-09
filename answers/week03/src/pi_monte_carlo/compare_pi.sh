#!/bin/bash

make clean && make all

BUILD_DIR="./build"
OUTPUT_FILE="comparison_results.txt"
VERSIONS=(baseline reduction rnd rnd_reduction rnd_local)
MAX_THREADS=8

# prints "<run_time>" (seconds) of a run
run_time() { OMP_NUM_THREADS=$1 "$BUILD_DIR/$2" | awk '/run_time/ {print $2}'; }
pi_value()  { OMP_NUM_THREADS=$1 "$BUILD_DIR/$2" | awk '/^pi/ {print $2}'; }

table() {
  local suffix=$1
  printf "%-8s" "Threads"
  for v in "${VERSIONS[@]}"; do printf "%-18s" "$v"; done
  echo
  for threads in $(seq 1 $MAX_THREADS); do
    printf "%-8d" "$threads"
    for v in "${VERSIONS[@]}"; do
      printf "%-18s" "$(run_time "$threads" "pi_monte_carlo_omp_${v}${suffix}")s"
    done
    echo
  done
}

{
  echo "Run time in seconds (n = 1e8)"
  echo
  echo "-O0 (no optimization flag)"
  table ""
  echo
  echo "-Ofast"
  table "_ofast"
  echo
  echo "Computed pi at $MAX_THREADS threads (exact: 3.14159265...)"
  for v in "${VERSIONS[@]}"; do
    printf "%-16s %s\n" "$v" "$(pi_value $MAX_THREADS "pi_monte_carlo_omp_${v}")"
  done
} | tee "$OUTPUT_FILE"
