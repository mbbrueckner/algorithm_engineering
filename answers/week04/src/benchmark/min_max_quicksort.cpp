#include <omp.h>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <numeric>
#include <parallel/algorithm>
#include <vector>

// compute the average of two integers without overflow
inline int64_t average(int64_t a, int64_t b) { return (a & b) + ((a ^ b) >> 1); }

// partitioning function for quicksort
inline int64_t partition(int64_t* arr, int64_t left, int64_t right, int64_t pivot,
                         int64_t& smallest, int64_t& biggest) {
  int64_t* left_ptr = &arr[left];
  int64_t* right_ptr = &arr[right];
  while (left_ptr < right_ptr) {
    smallest = (*left_ptr < smallest) ? *left_ptr : smallest;
    biggest = (*left_ptr > biggest) ? *left_ptr : biggest;
    if (*left_ptr > pivot) {
      --right_ptr;
      std::swap(*left_ptr, *right_ptr);
    } else {
      ++left_ptr;
    }
  }
  return left_ptr - arr;
}

inline void insertion_sort(int64_t* arr, int64_t left, int64_t right) {
  for (int64_t i = left + 1; i <= right; i++) {
    int64_t key = arr[i];
    int64_t j = i - 1;
    while (j >= left && arr[j] > key) {
      arr[j + 1] = arr[j];
      j = j - 1;
    }
    arr[j + 1] = key;
  }
}

// the core recursive quicksort function
void qs_core(int64_t* arr, int64_t left, int64_t right, const int64_t pivot) {
  if (right - left < 32) {
    insertion_sort(arr, left, right);
    return;
  }

  int64_t smallest = std::numeric_limits<int64_t>::max();
  int64_t biggest = std::numeric_limits<int64_t>::min();
  int64_t bound = partition(arr, left, right + 1, pivot, smallest, biggest);

  if (smallest == biggest) return;

#pragma omp task final(bound - left < 10000)
  qs_core(arr, left, bound - 1, average(smallest, pivot));
  qs_core(arr, bound, right, average(pivot, biggest));
}

// wrapper for the quicksort function
void min_max_quicksort(int64_t* arr, int64_t n, int num_threads = omp_get_max_threads()) {
#pragma omp parallel num_threads(num_threads)
#pragma omp single nowait
  qs_core(arr, 0, n - 1, n > 0 ? arr[average(0, n - 1)] : 0);
}

// class for generating random numbers
class Xoroshiro128Plus {
  uint64_t state[2]{};

  static inline uint64_t rotl(const uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

 public:
  explicit Xoroshiro128Plus(uint64_t seed = 0) {
    state[0] = (12345678901234567 + seed) |
               0b1001000010000001000100101000000110010010100000011001001010000001ULL;
    state[1] = (98765432109876543 + seed) |
               0b0100000011001100100000011001001010000000100100101000000110010010ULL;
    for (int i = 0; i < 10; i++) {
      operator()();
    }
  }

  uint64_t operator()() {
    const uint64_t s0 = state[0];
    uint64_t s1 = state[1];
    const uint64_t result = s0 + s1;

    s1 ^= s0;
    state[0] = rotl(s0, 24) ^ s1 ^ (s1 << 16);
    state[1] = rotl(s1, 37);
    return result;
  }
};

double mean(const std::vector<double>& v) {
  return std::accumulate(v.begin(), v.end(), 0.0) / v.size();
}

// takes a copy, because nth_element reorders the vector
double median(std::vector<double> v) {
  const size_t mid = v.size() / 2;
  std::nth_element(v.begin(), v.begin() + mid, v.end());
  if (v.size() % 2 == 1) return v[mid];
  // even size: average of the two middle values, the lower one is the max of the left half
  const double lower = *std::max_element(v.begin(), v.begin() + mid);
  return (lower + v[mid]) / 2.0;
}

bool verify_qs_correctness(int64_t size) {
  Xoroshiro128Plus generator(size);
  std::vector<int64_t> data(size);
  for (int64_t i = 0; i < size; ++i) {
    data[i] = generator();
  }
  std::vector<int64_t> data_copy = data;  // Duplicate for std::sort
  min_max_quicksort(data.data(), size);   // &data[0] is UB for size 0
  std::sort(data_copy.begin(), data_copy.end());
  return data == data_copy;  // check if arrays are equal
}

int main() {
  // test correctness of min_max_quicksort
  const std::vector<int64_t> sizes = {0, 1, 23, 133, 1777, 57462, 786453};
  for (const auto& size : sizes) {
    if (!verify_qs_correctness(size)) {
      std::cout << "min_max_quicksort is incorrect for size " << size << "!\n";
      return 1;
    }
  }

  const std::vector<int64_t> SIZES = {1000, 10000, 100000, 1000000, 10000000};
  const int64_t RUNS = 16;
  const int MAX_THREADS = omp_get_max_threads();

  // setup ouput csv
  std::ofstream csv("min_max_quicksort_results.csv");
  csv << "size,threads,std_sort_mean,std_sort_median,min_max_quicksort_mean,"
         "min_max_quicksort_median,gnu_parallel_sort_mean,gnu_parallel_sort_median\n";

  for (const int64_t SIZE : SIZES) {
    std::cout << "benchmarking size " << SIZE << '\n';

    // indexed as times[threads - 1][run]
    std::vector<double> std_sort_times(RUNS);
    std::vector<std::vector<double>> min_max_quicksort_times(MAX_THREADS,
                                                             std::vector<double>(RUNS));
    std::vector<std::vector<double>> gnu_parallel_sort_times(MAX_THREADS,
                                                             std::vector<double>(RUNS));

    std::vector<int64_t> data(SIZE);  // unsorted input of the current run
    std::vector<int64_t> work(SIZE);  // refilled from data before every measurement

    for (int64_t r = 0; r < RUNS; r++) {
      uint64_t seed = r;  // use different seeds each run
      Xoroshiro128Plus generator(seed);

      for (int64_t i = 0; i < SIZE; ++i) {
        data[i] = (int64_t)generator();
      }

      // measure std::sort
      work = data;
      double start = omp_get_wtime();
      std::sort(work.begin(), work.end());
      double end = omp_get_wtime();
      std_sort_times[r] = end - start;

      // threads used by min_max_quicksort and __gnu_parallel::sort
      for (int t = 1; t <= MAX_THREADS; t++) {
        omp_set_num_threads(t);  // __gnu_parallel::sort reads this setting

        // measure min_max_quicksort
        work = data;
        start = omp_get_wtime();
        min_max_quicksort(work.data(), SIZE, t);
        end = omp_get_wtime();
        min_max_quicksort_times[t - 1][r] = end - start;

        // measure __gnu_parallel::sort
        work = data;
        start = omp_get_wtime();
        __gnu_parallel::sort(work.begin(), work.end());
        end = omp_get_wtime();
        gnu_parallel_sort_times[t - 1][r] = end - start;
      }
    }

    // mean and median over all runs
    const double std_sort_mean = mean(std_sort_times);
    const double std_sort_median = median(std_sort_times);
    for (int t = 1; t <= MAX_THREADS; t++) {
      csv << SIZE << ',' << t << ',' << std_sort_mean << ',' << std_sort_median << ','
          << mean(min_max_quicksort_times[t - 1]) << ',' << median(min_max_quicksort_times[t - 1])
          << ',' << mean(gnu_parallel_sort_times[t - 1]) << ','
          << median(gnu_parallel_sort_times[t - 1]) << '\n';
    }
  }
}
