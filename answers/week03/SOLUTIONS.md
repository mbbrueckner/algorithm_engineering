# Week 3 exam assignments

## Task 01

>**Read Chapter 3 titled Programming Multi-core and Shared Memory Multiprocessors Using OpenMP (pp. 47–78) in Introduction to Parallel Computing (Trobec et al., 2018).**


> When run with one thread per logical core, threads from Listing 3.1 display their numbers randomly, while those from Listing 3.2 show them in the same order. Explain why.


**Listing 3.1:**
The only thing each thread does is print its own thread number, so there is practically no computation, and what little there is, is identical for all threads.
All threads therefore reach `printf` at nearly the same time, and the order is decided by chance: exactly when the OS starts each thread, scheduling, cache state, and competition for the lock on `stdout`. Nothing enforces an order, so it differs from run to run.

**Listing 3.2:**
Here the work differs per thread: thread `t` computes `fib(45 + t)`. 
The naive `fib()` has exponential running time ($O(\phi^n)$, $\phi \approx 1.618$), so each additional `t` multiplies the computational demand by about 1.6. 
Thread 0 finishes first, then thread 1, and so on. Since these differences in running time are far larger than the random jitter from 3.1, the threads reach `printf` in ascending order. 
Note that this order is not guaranteed by OpenMP, it follows only from the differences in running time.

>What do you think, does the code snippet in Listing 3.10 use the cores efficiently, why yes, why no. Consider also the variable size in your argumentation.

The code in Listing 3.10 looks well balanced, but whether it uses the cores efficiently mainly depends on the value of `size`. 
Because every (i,j)-iteration writes exactly one cell of `aux_plane`, there are no races (i.e. no locks/atomics needed) and the iterations run independently. 
Also the load is balanced well. 
Every cell roughly costs the same and with the default static schedule, all $\text{size}^2$ iterations are distributed equally. 
Static scheduling here is also beneficial for locality: every thread gets a contiguous block of rows, so rows i-1, i and i+1 are likely to already be in the cache of the own core. 
The implicit barrier at the end of the loop is needed to ensure correctness of the program because generation g+1 needs the full generation g, so there is no further potential in improving the performance by using `nowait`.

On the other hand, the parallel region is opened inside the `while` loop, so every generation pays a fork/join and a barrier.
This cost is roughly constant and does not depend on `size`, while the actual work per generation grows with $\text{size}^2$.
Therefore, the efficiency mainly depends on the ratio between these two.
With small sizes (e.g. 10x10; Fig. 3.8), one generation consists of only 100 cells, which take just a few nanoseconds each. 
The whole generation is computed faster than the overhead of the parallel region and the barrier, so the parallel version can even be slower than the sequential one.
Additionally, each thread only gets a few cells, and if $\text{size}^2$ is smaller than the number of threads, some threads get no work at all.
Since the cells are of type `char`, one 64-byte cache line holds 64 cells, so with a small plane several threads will write to the same cache line of `aux_plane`, which leads to false sharing.

With large sizes, the overhead per generation becomes negligible compared to the work.
Every thread gets enough cells and false sharing only occurs at the few chunk borders.
In this case the speedup can get close to the number of cores.
However, the computation per cell is very small compared to the memory accesses, so the code is memory bound.
Once both arrays (together $2 \cdot \text{size}^2$ bytes) no longer fit into the cache, the speedup is limited by the memory bandwidth and not by the number of cores anymore.
Also `collapse(2)` does not help here, because there are already enough rows for all threads, and it only adds some index computation.

The placement of `#pragma omp parallel for ...` could be optimized by putting `#pragma omp parallel` before the while loop and using `#pragma omp for ...` inside.
This would create the thread team only once instead of `gens` times, but the barrier per generation is still required.
For small sizes, an `if(size > threshold)` clause could additionally make sure that the loop is executed sequentially when the parallel overhead is larger than the work.

>From Lecture 1, take your parallelized version of pi_monte_carlo.cpp and modify it based on the insights from Example 3.5 on computing π using random shooting, particularly the random number generation method. 
>Report the changes you do and their impact on performance.

I made three changes to my existing code from week 01 (`answers/week01/src/pi_monte_carlo/pi_monte_carlo_omp.cpp`):
  1. using `parallel for` with `reduction` instead of the manual loop and value handling
  2. using the pseudo random number generator from Example 3.5 (`rnd()`, a linear congruential generator) instead of `default_random_engine` and `uniform_real_distribution`
  3. keeping the seed in a thread-private local variable instead of the shared `seeds[]` array from Example 3.5

To compare which change had which impact, I added four versions besides the baseline (`reduction`, `rnd`, `rnd_reduction`, `rnd_local`) and compared them via a script I generated with AI:

```
Run time in seconds (n = 1e8)

-O0 (no optimization flag)
Threads baseline          reduction         rnd               rnd_reduction     rnd_local         
1       7.30352s          7.27143s          1.29258s          1.2856s           1.10294s          
2       3.88609s          3.74588s          0.759484s         0.782529s         0.572201s         
3       2.60431s          2.58623s          0.560348s         0.545845s         0.391903s         
4       2.11704s          2.05483s          0.457735s         0.689624s         0.307705s         
5       2.10579s          1.80591s          0.607239s         0.442842s         0.261001s         
6       1.63281s          1.70595s          0.617322s         0.455399s         0.232376s         
7       1.58071s          1.63288s          0.592802s         0.600147s         0.203723s         
8       1.45719s          1.45222s          0.58214s          0.486501s         0.185471s         

-Ofast
Threads baseline          reduction         rnd               rnd_reduction     rnd_local         
1       2.0515s           1.99877s          0.282186s         0.254674s         0.25173s          
2       1.00903s          1.00932s          0.121244s         0.121425s         0.121692s         
3       0.688979s         0.69114s          0.084586s         0.084053s         0.084271s         
4       0.558454s         0.556171s         0.063305s         0.063558s         0.063259s         
5       0.450558s         0.446505s         0.054903s         0.054457s         0.055388s         
6       0.388813s         0.391471s         0.046807s         0.048063s         0.047675s         
7       0.347633s         0.346764s         0.043465s         0.042327s         0.043951s         
8       0.315768s         0.32781s          0.040355s         0.041319s         0.038456s         

Computed pi at 8 threads (exact: 3.14159265...)
baseline         3.14187
reduction        3.14187
rnd              3.1416
rnd_reduction    3.1416
rnd_local        3.1416
```

**Impact on performance** (8 threads, `-Ofast`, baseline: 0.316 s):
- **Random number generator (`rnd`):** 
    This by far had the most influence on the performance:  0.040 s, i.e. about 8x faster (about 2.5x without `-Ofast). 
    The new random number generator, only needs one multiplication, one addition and a bit mask on a single `unsigned int`, while `default_random_engine` (in libstdc++ a `minstd_rand0` with modulo $2^{31}-1$) plus `uniform_real_distribution` is much more expensive per number. 
    Since the loop body does almost nothing else, the generator dominates the run time.
- **Reduction:** 
  Practically no difference (baseline vs. `reduction`, `rnd` vs. `rnd_reduction`). 
- **Thread-local seed (`rnd_local`):** 
  Without `-Ofast, it is about 3x faster than `rnd` (0.58 s vs. 0.19 s at 8 threads). 
  The `seeds[]` array is small, so all seeds lie in the same cache line, and every call of `rnd()` writes to it, which causes false sharing.
  With `-Ofast`, the difference almost vanishes, because the compiler likely keeps the local seed in a register.
- **Speedup:** 
  `rnd_local` scales well without optimization (1.10 s to 0.19 s, about 6x at 8 threads). 
  With `-Ofast`, the speedup of all versions is lower (about 6.5x for `rnd_local`) since the remaining work per thread is tiny.

**Drawbacks of `rnd`:** 
The generator has only a 24 bit state, so its period is at most $2^{24} \approx 16.7$ million numbers, while we draw $2 \cdot 10^8$ numbers, so the sequence repeats. 
Pi is still computed correctly here (3.1416), but the quality of the random numbers is clearly worse than with `default_random_engine`.

## Task 02 
>**Do the coding warmup on slide 20. (optional)**

>Parallelize the serial $\pi$ program (pi_numerical_integration.cpp ) from the first lecture by adding only one extra line of code.

The one extra line is `#pragma omp parallel for reduction(+ : sum)`. 
Run time drops from 0.033 s (serial) to 0.010 s (about 3.3x).

>The program on page 21 generates and saves an image of the mandelbrot set. 
>Reduce the runtime of the program without degrading the image quality.

Only parallelizing the pixel computation (0.94 s instead of 2.26 s) is not enough, because writing 16M pixels one by one with `operator<<` stays serial and becomes the bottleneck. Therefore:
- a look-up table maps each gray value to its string (`"0\n"` … `"255\n"`), so no int-to-text conversion per pixel is needed
- each row is built as its own string inside the `parallel for` (`schedule(dynamic)`, since rows inside the set need more iterations), so formatting also runs in parallel
- afterwards the rows are written in order with one `write` per row

**Result:** 0.36 s (about 6.3x faster than serial). The image is byte-identical to the original (checked with `cmp`), so the quality is unchanged.
