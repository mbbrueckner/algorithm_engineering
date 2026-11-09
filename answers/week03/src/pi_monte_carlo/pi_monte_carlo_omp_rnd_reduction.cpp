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

  int n = 100000000;                  // number of points to generate
  int counter = 0;                    // counter for points lying in the first quadrant
  auto start_time = omp_get_wtime();  // omp_get_wtime() is an OpenMP library routine

  // compute n points and test if they lie within the first quadrant of a unit
  // circle
#pragma omp parallel for reduction(+ : counter)
  for (int i = 0; i < n; ++i) {
    int thread = omp_get_thread_num();
    auto x = rnd(&seeds[thread]);  // generate random number between 0.0 and 1.0
    auto y = rnd(&seeds[thread]);  // generate random number between 0.0 and 1.0
    if (x * x + y * y <= 1.0) {    // if the point lies in the first quadrant of a unit circle
      ++counter;
    }
  }

  auto run_time = omp_get_wtime() - start_time;
  auto pi = 4 * (double(counter) / n);

  cout << "pi: " << pi << endl;
  cout << "run_time: " << run_time << " s" << endl;
  cout << "n: " << n << endl;
}
