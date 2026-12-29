# Week 6 exam assignments

All measurements below were done on my PC (AMD Ryzen 7 9700X, specs see week 4) with g++ 16.2.1.
The given times are the median of 5 runs.

## Task 01

> Name some characteristics of the instructions sets: SSE, AVX(2) and AVX-512

All three are SIMD extensions of the x86 instruction set, i.e. one instruction is applied to multiple values at once.
They mainly differ in the length and number of their vector registers:

|                            | SSE - SSE4.2     | AVX, AVX2        | AVX-512          |
| -------------------------- | ---------------- | ---------------- | ---------------- |
| Years of launch            | 1999 - 2009      | 2011, 2013       | 2017             |
| Vector length              | 128 bit          | 256 bit          | 512 bit          |
| Registers (64-bit mode)    | `xmm0` - `xmm15` | `ymm0` - `ymm15` | `zmm0` - `zmm31` |
| `float` / `int` per vector | 4                | 8                | 16               |
| `double` per vector        | 2                | 4                | 8                |

- **SSE:** The first version only supported `float` vectors, `double` and integer vectors followed with SSE2.
- **AVX(2):** AVX extended the floating-point instructions to 256 bit, AVX2 did the same for most integer instructions. AVX also introduced instructions with three operands (`c = a + b`), so the result doesn't have to overwrite one of the inputs.
- **AVX-512:** Besides longer vectors, it has twice as many registers and additional mask registers (`k0` - `k7`), which apply an operation only to selected elements. This helps to vectorize loops with branches.

The registers overlap: `xmm0` is the lower half of `ymm0`, which is the lower half of `zmm0`.

AVX-512 is not available on every CPU.
Modern Intel mainstream CPUs usually only support up to AVX2, while my Ryzen 7 9700X does support AVX-512.
Therefore, a program compiled with `-march=native` might not run on another machine.

## Task 02

> How can memory aliasing affect performance

Memory aliasing means that two pointers may point to the same memory location.
The compiler is only allowed to do safe optimizations, so if it can't rule out aliasing, it has to assume it.
This can prevent optimizations like vectorization, even if the pointers never actually overlap.

An example is `sum_all` from the lecture:

```cpp
void sum_all(const int *arr, int *dest, int n) {
  *dest = 0.0;
  for (int i = 0; i < n; i++) {
    *dest = *dest + arr[i];  // arr and dest may point to same value
  }
}
```

If `dest` points to an element of `arr`, each write to `*dest` changes a value that is read later.
So the compiler has to write `*dest` back to memory in every iteration and can't add up multiple elements at once.

There are multiple ways to avoid this:
- `__restrict__` promises the compiler that the pointers don't overlap (if they do anyway, the behavior is undefined)
- summing into a local variable and writing it to `*dest` once after the loop
- in some loops, the compiler helps itself by checking for overlaps at run time and choosing between a vectorized and a scalar version, which costs a small overhead

**Results** (`src/pointer_aliasing/pointer_aliasing.cpp`, 96 ints, $10^8$ calls):

|               | possible aliasing | `__restrict__` | speedup |
| ------------- | ----------------- | -------------- | ------- |
| default       | 0.114 s           | 0.115 s        | 1.0x    |
| `-fno-inline` | 2.01 s            | 0.71 s         | 2.8x    |

With the default flags there was no difference at all.
The reason for this might be that GCC inlines `sum_all` into `main`, where it can see that both pointers come from different allocations, so it vectorizes both versions.
Only with `-fno-inline` the effect shows up, because then the function has to work for any pointers.
So aliasing is mainly a problem if the compiler can't see where the pointers come from, e.g. if the function is in another source file.

## Task 03

> What are the advantages of unit stride (stride-1) memory access compared to accessing memory with larger strides (for example, stride-8)?

- **Better use of cache lines and bandwidth:** Data is always loaded from RAM in whole cache lines (64 bytes, i.e. 8 `double`). With stride-1 all 8 values are used, with stride-8 only one of them, so 7/8 of the memory bandwidth is wasted.
- **Easier vectorization:** With stride-1, a vector register can be filled with a single load. With stride-8, the values have to be collected from different cache lines first (e.g. with gather instructions), which often isn't worth it.
- **Fewer cache and TLB misses per element:** With stride-1 only every 8th access touches a new cache line, with stride-8 every access does. The accessed elements are also spread over 8 times as many memory pages.
- **Prefetching:** The hardware prefetcher can detect both patterns, but with stride-1 every prefetched cache line is fully used.

**Results** (`src/strided_access/strided_access.cpp`, array with $5 \cdot 10^8$ `double`, 4 GB):

|                   | summed elements   | run time |
| ----------------- | ----------------- | -------- |
| stride-8 (`sum1`) | $6.25 \cdot 10^7$ | 0.089 s  |
| stride-1 (`sum2`) | $5 \cdot 10^8$    | 0.074 s  |

Although `sum2` adds up 8 times as many elements, it is even a bit faster.
Both functions have to load the same number of cache lines from RAM, so the run time is dominated by the memory bandwidth and not by the additions.
In addition, GCC only vectorized `sum2` (checked with `-fopt-info-vec`).

## Task 04

> When would you prefer arranging records in memory as a Structure of Arrays?

I would prefer a Structure of Arrays (SoA) if the same operation is applied to one or a few fields over many records, e.g. computing the min, max, sum or average of one field, like in column store databases.
This has two advantages:

- **Less unnecessary data:** The values of one field are contiguous in memory (stride-1), so only the needed fields are loaded into the cache. With an Array of Structures (AoS), the other fields of each record are loaded as well.
- **Easier vectorization:** A vector register can be filled directly with values of the same field. With AoS, the fields are interleaved (`x y z x y z ...`) and have to be rearranged first.

The second point also holds if all fields are needed, as the example from the lecture (squared distances between pairs of points) shows.

**Results** (`src/soa_vs_aos/soa_vs_aos.cpp`, 512 points, $10^7$ repetitions):

|     | run time |
| --- | -------- |
| AoS | 0.669 s  |
| SoA | 0.213 s  |

SoA is about 3.1x faster, although both versions read the same amount of data and everything fits into the L1 cache.
GCC vectorized both loops with 512-bit vectors, so the difference probably comes from the additional permutation instructions that AoS needs to sort the `x`, `y` and `z` values into separate registers.

I would prefer AoS if usually all fields of single records are accessed, especially in random order (e.g. looking up, inserting or sorting records).
There, one record often fits into a single cache line, while with SoA every field causes its own cache miss.
A compromise is AoSoA (Array of Structures of Arrays), where small blocks with the length of a vector are stored as SoA, so it can be vectorized and the fields of a record still stay close together.
