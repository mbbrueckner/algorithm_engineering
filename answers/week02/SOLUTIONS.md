# Week 2 exam assignments

## Task 01

> What causes false sharing? Describe it visually by creating your own graphic.

![image](false_sharing.drawio.png)

My graphic shows four steps of false sharing:

First the variables have to be found by searching all caches down to the RAM.
Afterwards a whole cache line (here 4 elements) is copied into the L1 cache.
When two threads access different variables that are so close in memory that they are in the same cache line, actions of one or both of them invalidate the cache of the other.
In conclusion, even if the variable needed in one thread is still correct, the whole cache line has to be copied again.

So false sharing is caused by independent variables sharing one cache line, which makes the cache coherence protocol treat them as shared data although the threads never access the same variable.

Software uses: https://app.diagrams.net

---

## Task 02

>  Read the paper There’s plenty of room at the Top: What will drive computer performance after Moore’s law?
> Explain in detail the figure Performance gains after Moore’s law ends. (on the first page)

The title "There's plenty of room at the Top" refers to Richard Feynman's address to the American Physical Society in 1959: "There's Plenty of Room at the Bottom".
Back then he stated that things could be built much smaller, and thereby foresaw a process called "miniaturization" that would go on for over 50 years.
For computers this meant a drastically rising number of transistors per chip.
In 1975 Intel founder Gordon Moore predicted a doubling every two years, which became known as Moore's law.
Until about 2004 transistors would not only become smaller but also much faster and more energy efficient.
But in recent years, chip vendors got close to physical limits and miniaturization stalled (e.g. Intel's 10 nm process was planned for 2016 but arrived in 2019).
This led to the main statement of the paper: "there isn't much more room at the Bottom" and the question where improvements should come from in the future.
According to Leiserson et al. the answer is the "Top" of the computing stack, which is illustrated in the figure "Performance gains after Moore's law ends".

The graphic shows the "computing technology stack" (the layers a computer system consists of) schematically:
On the lower part are multiple layers labeled "The Bottom; for example, semiconductor technology" in an upside-down pyramid-like manner.
This part represents the physics of semiconductors and chip manufacturing, which are the foundation of all layers above.
On the upper part is "The Top", which consists of three layers: Software, Algorithms and Hardware architecture, each with their opportunities and examples.
The caption states that in the post-Moore era improvements in computing power have to come more from the Top rather than the Bottom of the computing technology stack, reversing the historical trend.

**Software:**
The first of three layers on the Top is Software and the associated performance engineering, where the idea is to restructure code to make it run faster.
According to the paper, this offers great potential because software engineering in the Moore era was about short development times rather than efficiency, since hardware made programs faster anyway.
The authors provide two examples: removing software bloat and tailoring software to hardware features.
"Bloat" refers to inefficiencies in code that came along with rapid development.
A common cause for this is reduction: rather than solving a problem directly, one uses existing software for a similar problem.
This can shorten the time programmers need to write code, but on the other hand costs efficiency.
This effect is particularly noticeable when reductions build on one another.
Another reason for bloat is the programming language the code is written in: the first three rows of Table 1 all realize the same naive matrix-matrix multiplication, but in Python, Java and C.
Only from using C instead of Python, the absolute speedup was 47 x.
Besides removing bloat, tailoring software to hardware is crucial to get the maximum performance possible.
This can be achieved by exploiting parallelism, locality and vectorization.
Table 1 shows that combining these techniques brought another ~1,300 x speedup over the naive C version (over 60,000 x compared to Python).
Despite all these opportunities, software performance engineering comes with downsides: code becomes more complex and developers need more knowledge, which causes longer development times.

**Algorithms:**
Another technology on the Top is algorithms.
Developing newer and better algorithms is a great way to increase performance independently of faster hardware.
A classic example is the max-flow problem.
Figure 1 shows a comparison between the effects of faster hardware and newer algorithms, which are surprisingly comparable.
The plot also shows that this progress happens in an uneven and sporadic manner and that performance jumps become smaller over time, until they eventually stop.
Many improvements of algorithms come from either new problem domains or new machine models.
For example, machine learning, social networks, robotics, etc. brought a large number of new algorithms.
Also, many existing algorithms assume the serial RAM model from the 60s/70s and are not aware of modern architectures, which is why developing new machine models is important.

**Hardware architecture:**
The last of the three layers of the Top on the graphic is hardware architecture.
During the Moore era, architects used more and more transistors to make serial computations faster.
In the post-Moore era the approach is reversed: chip functions are built with fewer transistors and less area.
This is known as hardware streamlining and frees space for more parallel circuitry.
With Dennard scaling ending around 2005 (Fig. 2), chip vendors are now investing in multi-core architectures.
While serial performance (SPECint) only increased by around 3 x from 2004 to 2015, parallel performance increased by around 30 x (SPECint rate).
Two examples for new hardware approaches are processor simplification and domain specialization.
While simplification aims at reducing the number of transistors per core by omitting expensive hardware to fit more cores on chips, domain specialization is about building dedicated hardware for special use cases, such as GPUs or TPUs.
As promising as streamlining sounds for increasing core counts and the parallel performance of computers, the outcome highly depends on whether the problem can be solved in parallel.

This shows the dependence of the different layers of the Top: new architectures are designed for parallelism, which means new algorithms need to be developed to use this hardware, and on top of that, software has to be written in a way that exposes enough parallelism and locality for the hardware to exploit, as versions 4 to 7 in Table 1 show.

In conclusion the figure illustrates that the source of performance gains is shifting from the Bottom to the Top of the computing technology stack, reversing the historical trend.
However, the gains at the Top differ fundamentally from those at the Bottom.
While miniaturization made every program faster without any changes to the software, the gains at the Top are opportunistic, uneven and sporadic, and they suffer from diminishing returns.
Because the layers of the Top depend on each other, improvements often require coordinated changes across software, algorithms and hardware, which makes them costly.
Still, the authors are convinced that there is plenty of room at the Top to keep computer performance growing after Moore's law ends.

---

## Task 03

> Do the coding warmup on slide 20. (optional)
>   1. Fix the race condition bug on page 13 with a std::mutex

The bug was fixed by adding a mutex `mtx` and locking it for the calculation of pi.

``` cpp
...
#include <mutex>
...

int main() {
  ...
  mutex mtx;
  ...
#pragma omp parallel num_threads(4)
  {
    ...
    mtx.lock();
    pi += sum_local * 4 * width;
    mtx.unlock();
    ...
  }
  ...
}
```

>   2. Reduce the runtime of the image denoising program on slide 16 by adding an appropriate schedule

Since the workload was unbalanced I tried dynamic scheduling with different chunk sizes.
Out of 64, 32, 16, 8, 4, 2, 1 chunk size 1 was by far the best.
A possible explanation for this is that the work per iteration grows quadratically (`denoised_images[i] = denoise_image(images[i], i * i);`).

``` cpp
...
#pragma omp parallel for num_threads(4) schedule(dynamic, 1)
...
```

> 3. What schedule on slide 18 produces the following (bad) pattern?

Since the output shows that thread 0 works on 22 consecutive iterations, the schedule used is either `static, 22` or `dynamic, 22`.

---

## Task 04

> Rewrite the program for estimating $\pi$ from the last lecture (`pi_numerical_integration.cpp`) so that it is parallelized with the `#pragma omp for` construct.

Since the sum needs `#pragma omp atomic` to avoid the race condition on `sum`, the overhead outweighs the effect of parallelization.
On my machine, the unparallelized version was done after 0.361928 seconds but the version with the default of 8 threads (no `num_threads` set) needed 16.7398 seconds.

```cpp
...
int main() {
  ...
#pragma omp parallel
  {
#pragma omp for
    for (int i = 0; i < num_steps; i++) {
      double x = (i + 0.5) * width;  // midpoint
#pragma omp atomic
      sum = sum + (1.0 / (1.0 + x * x));  // add new height of a rectangle
    }
  }
  ...
}
```

In contrast the version in week 1's coding warmup with reduction was an improvement over the baseline version.
Instead of `atomic`, the reductio gives each thread a private partial sum that OpenMP combines at the end:

```cpp
#pragma omp parallel for reduction(+ : sum)
for (int i = 0; i < num_steps; i++) {
  double x = (i + 0.5) * width;  // midpoint
  sum += 1.0 / (1.0 + x * x);    // add new height of a rectangle
}
```

With this, the run took about 0.06 seconds (8 threads), roughly 6 times faster than the serial version (about 0.35 seconds) and several hundred times faster than the `atomic` version.

---
