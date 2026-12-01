#include <omp.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <random>
using namespace std;

vector<int> get_random_int_vector(int n) {
  default_random_engine re{random_device{}()};
  uniform_int_distribution<int> next_rand{INT32_MIN, INT32_MAX};
  vector<int> v(n);
  for (auto& num : v) {
    num = next_rand(re);
  }
  return v;
}

inline void merge(const int* __restrict__ a, const int* __restrict__ b, int* __restrict__ c,
                  const int a_size, const int b_size, const int c_size) {
  int idx_a = 0;
  int idx_b = 0;
  for (int i = 0; i < c_size; ++i) {
    if (idx_a == a_size) {
      c[i] = b[idx_b++];
    } else if (idx_b == b_size) {
      c[i] = a[idx_a++];
    } else {
      c[i] = (a[idx_a] < b[idx_b]) ? a[idx_a++] : b[idx_b++];
    }
  }
}

void merge_sort_naive(int* arr, int n) {  // slow merge sort
  if (n > 1) {                            // TODO: use insertion sort for small n
    const int size_a = n / 2;
    const int size_b = n - size_a;
    // TODO: make next recursive call a task
    merge_sort_naive(arr, size_a);           // recursive call
    merge_sort_naive(arr + size_a, size_b);  // recursive call
    // TODO: here should be a taskwait
    int* c = new int[n];  // TODO: avoid using heap for small n
    merge(arr, arr + size_a, c, size_a, size_b, n);
    memcpy(arr, c, sizeof(int) * n);
    delete[] (c);
  }
}

void insertion_sort(int* arr, int n) {
  int64_t j;
  int64_t key;

  for (int64_t i = 0; i < n; ++i) {
    j = i;
    key = arr[i];
    while (j > 0 && arr[j - 1] > key) {
      arr[j] = arr[j - 1];
      --j;
    }

    arr[j] = key;
  }
}

void merge_sort_fast(int* arr, int n, int insert_cutoff = 32, int task_cutoff = 10000,
                     int heap_cutoff = 8192) {
  if (n > insert_cutoff) {
    const int size_a = n / 2;
    const int size_b = n - size_a;

    // first half as a task, second half on the current thread
#pragma omp task final(size_a <= task_cutoff)
    merge_sort_fast(arr, size_a, insert_cutoff, task_cutoff, heap_cutoff);
    merge_sort_fast(arr + size_a, size_b, insert_cutoff, task_cutoff, heap_cutoff);

#pragma omp taskwait
    if (n < heap_cutoff) {  // allocate array on the stack for small n
      // sometimes called _alloca() or _malloca(), or "int c[n]"
      int* c = (int*)alloca(n * sizeof(int));
      merge(arr, arr + size_a, c, size_a, size_b, n);
      memcpy(arr, c, sizeof(int) * n);  // copying can be tuned away...
      return;
    }

    int* c = new int[n];  // TODO: avoid using heap for small n
    merge(arr, arr + size_a, c, size_a, size_b, n);
    memcpy(arr, c, sizeof(int) * n);
    delete[] (c);
    return;
  }
  insertion_sort(arr, n);
}

int main(int argc, char* argv[]) {
  if (argc > 5) {
    std::cerr << "Usage: " << argv[0]
              << " [insert_cutoff] [task_cutoff] [heap_cutoff] [compare | fast]\n";
    return 1;
  }

  const int insert_cutoff = (argc > 1) ? atoi(argv[1]) : 32;
  const int task_cutoff = (argc > 2) ? atoi(argv[2]) : 10000;
  const int heap_cutoff = (argc > 3) ? atoi(argv[3]) : 8192;
  const string mode = (argc > 4) ? argv[4] : "compare";

  const int n = 100000000;
  vector<int> v = get_random_int_vector(n);
  double start;

  vector<int> v_std, v_naive;
  if (mode == "compare") {
    v_std = v;
    v_naive = v;
  }

  start = omp_get_wtime();
#pragma omp parallel
#pragma omp single
  merge_sort_fast(v.data(), n, insert_cutoff, task_cutoff, heap_cutoff);

  if (mode == "compare") {
    cout << "fast: " << omp_get_wtime() - start << " seconds" << endl;

    start = omp_get_wtime();
    sort(begin(v_std), end(v_std));
    cout << "std::sort: " << omp_get_wtime() - start << " seconds" << endl;

    start = omp_get_wtime();
    merge_sort_naive(v_naive.data(), n);
    cout << "naive: " << omp_get_wtime() - start << " seconds" << endl;

    if (v != v_naive) {
      cout << "naive merge sort implementation is buggy\n";
      return 1;
    }

    if (v != v_std) {
      cout << "sort implementation is buggy\n";
      return 1;
    }
    return 0;
  }
  cout << omp_get_wtime() - start << endl;
  return 0;
}