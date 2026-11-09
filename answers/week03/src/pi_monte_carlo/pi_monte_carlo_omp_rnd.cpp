#include <omp.h>

#include <iostream>
#include <random>

using namespace std;

double rnd(unsigned int* seed) {
  *seed = (1140671485 * (*seed) + 12820163) % (1 << 24);
  return ((double)(*seed)) / (1 << 24);
}

int main() {
  unsigned int seeds[omp_get_max_threads()];
  for (int thread = 0; thread < omp_get_max_threads(); thread++) seeds[thread] = thread;

  int n = 100000000;  // number of points to generate
  int counter = 0;    // counter for points lying in the first quadrant of a unit circle
  auto start_time = omp_get_wtime();  // omp_get_wtime() is an OpenMP library routine

#pragma omp parallel
  {
    int thread_id = omp_get_thread_num();    // thread id for local seed + start val
    int thread_num = omp_get_num_threads();  // number of threads for step size

    int local_counter = 0;  // local counter for each thread

    // compute n points and test if they lie within the first quadrant of a unit
    // circle
    for (int i = thread_id; i < n; i += thread_num) {
      int thread = omp_get_thread_num();
      auto x = rnd(&seeds[thread]);  // generate random number between 0.0 and 1.0
      auto y = rnd(&seeds[thread]);  // generate random number between 0.0 and 1.0
      if (x * x + y * y <= 1.0) {    // if the point lies in the first quadrant of a unit circle

        ++local_counter;
      }
    }
#pragma omp atomic
    counter += local_counter;  // add up local counters once per thread
  }

  auto run_time = omp_get_wtime() - start_time;
  auto pi = 4 * (double(counter) / n);

  cout << "pi: " << pi << endl;
  cout << "run_time: " << run_time << " s" << endl;
  cout << "n: " << n << endl;
}
