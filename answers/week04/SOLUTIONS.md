# Week 4 exam assignments

## Task 01

>**Benchmark min_max_quicksort against `std::sort` and `__gnu_parallel::sort`. (you can adjust min_max_quicksort.cpp as necessary)**

### Benchmarking environment:

- **OS:** CachyOS x86_64
- **Kernel:** Linux 7.3.6-3-cachyos
- **CPU:** AMD Ryzen 7 9700X
  - Cores: 8
  - Threads: 16
  - max. clock speed: 5.5 GHz
- **RAM:** 32 GB DDR5; 6000 MHz CL36
- **Compiler:** g++ (GCC) 16.2.1 20261122
- **Compiler flags:** `-std=c++17 -O3 -march=native -fopenmp`

![Speedup over std::sort](src/benchmark/scaling.svg)

### Observations

**1. Scaling with number of threads**

With 1 thread, `min_max_quicksort` is slower than `std::sort` (speedup ~0.89), while `__gnu_parallel::sort` is equally fast (speedup ~1.0).
The reason for this might be that `min_max_quicksort` does more work per element (i.e. tracking min/max) and that the partitioning branches per element (`if (*left_ptr > pivot)`), which might cause branch mispredictions on random data.
Also, in single-threaded 'mode', `__gnu_parallel::sort` falls back to `std::sort`, which is highly optimized.

With more threads, both algorithms scale sublinearly, with the maximum speedup for `min_max_quicksort` at 15/16 threads (speedup ~5.6) and for `__gnu_parallel::sort` at 14 threads (speedup ~8.8).
Overall, `__gnu_parallel::sort` scales better.
The reason for this might be that the first partitioning step of `min_max_quicksort` is done sequentially, while `__gnu_parallel::sort` (by default a multiway mergesort) splits the array directly and sorts each part sequentially in its own thread.
The critical path of `min_max_quicksort` is $\approx n + \frac{n}{2} + \frac{n}{4} + \dots \approx 2n$, while the total work is $O(n \log n)$, so the maximum parallelism is just $O(\log n)$ (cf. Amdahl's law).

What was also really interesting to observe is that above 8 threads the increase in performance stagnates.
This might be because the AMD Ryzen 7 9700X has only 8 physical cores but 16 threads, so SMT (Hyperthreading) adds comparatively little to the performance of both algorithms.

Also, the speedup of `__gnu_parallel::sort` drops a bit at 15-16 threads, which might be because at 16 threads every logical core is in use and other processes interrupt some of the threads.

Further reasons for the sublinear scaling are:
- Memory bandwidth: $10^7 \times 8$ bytes $= 80$ MB don't fit into the 32 MB L3 cache
- Additional memory needed by mergesort
- Boost clock: with one active core, the CPU can clock higher (up to 5.5 GHz) than under full load

**2. Dependence on array size**

With smaller arrays, both parallel algorithms run slower than `std::sort`, because both parallel versions have fixed overheads (waking threads, synchronization, allocating buffers, etc.).
The break-even point lies between $10^4$ and $10^5$ for `min_max_quicksort` and between $10^5$ and $10^6$ for `__gnu_parallel::sort`.
`min_max_quicksort` might pay off sooner because its fixed overhead is smaller, but at $10^6$ `__gnu_parallel::sort` regains the lead, because its overhead is amortized and its better parallelism wins.

**3. Median vs. mean**

The plots based on the median (top row) and on the mean (bottom row) are almost identical, so the measurements are quite stable.
Small differences only show up at high thread counts, e.g. `__gnu_parallel::sort` with 16 threads (median ~8.4, mean ~8.0).
This might be because under full load other processes cause single outliers, which pull down the mean but hardly affect the median.
Therefore, the median is the more robust measure here.


# Coding Warmup

> Try to speed up the naive merge sort implementation on page 7

See `src/coding_warmup/merge_sort/*`.
I implemented the TODOs from the lecture with insertion sort-cutoff, task-cutoff and  heap-cutoff  as command line arguments with fallback to the parameters in the lecture. 
`grid_search.sh` performs a grid search over several parameters to get the best tradeoff for each system: 

-  Macbook Air M2 (16GB): `fastest: insert=64 task=1000 heap=2048 (2.42166 seconds)`
-  PC (specs see Task 01):`fastest: insert=64 task=5000 heap=4096 (1.86329 seconds)`


> On page 15 you have become acquainted with multithreaded merging. 
> On page 18 is an actual singlethreaded implementation of the algorithm. 
> Parallelize the singlethreaded implementation with tasks

See `src/coding_warmup/merge_single_threaded/*`.
`compare.sh` builds and runs both, the parallelized and single-threaded version for comparison.
 
