# Week 6 exam assignments

## Task 01

> Explain three vectorization clauses of your choice that can be used with `#pragma omp simd`.

1. `reduction(reduction-identifier : list)`

  If each iteration reads and writes the variables in `list`, iteration n+1 depends on iteration n and the loop cannot be vectorized safely.
  To solve this, `reduction` gives each SIMD lane a private copy of all variables in `list`.
  This copy is then initialized with the neutral element of the used `reduction-identifier` (e.g. 0 for `+`, 1 for `*`).
  The `reduction-identifier` specifies which operation is used (`+, -, *, &, |, ^, &&, ||`).
  At the end of the loop, the private copies are combined into the final result with this operation.

2. `safelen(n)`

  If a dependency reaches over multiple iterations (e.g. `a[i] = a[i-4] + b[i]`), some iterations might be independent and others are not.
  The `safelen(n)` clause specifies how many consecutive iterations can safely be executed together (in this case n = 4, so at most 4 iterations can run simultaneously).
  In contrast to `simdlen(n)`, which is only a hint for the preferred vector length and can at worst reduce the performance, `safelen(n)` is an upper limit that is required for correctness. If it is set too high, the loop may produce wrong results. 

3. `aligned(a, b : 64)`

  In C++, tools like `aligned_alloc` allow programmers to align their memory (e.g. to 64 bytes), but the compiler usually doesn't know about this alignment.
  The `aligned` clause tells the compiler that `a` and `b` are 64-byte aligned, so it can use aligned SIMD loads and stores.
  The clause does not align the data itself. The programmer has to ensure that the alignment is correct, otherwise undefined behavior occurs.


## Task 02

> On slide 17 is a graphic for SSE data types and how these data types occupy the XMM vector registers, create a similar graphic for AVX512 data types (`__m512, __m512d, _m512i`), how they occupy ZMM vector registers.

![AVX-512 data types](src/avx512/avx512_data_types.svg)

*Figure: AVX-512 data types in a ZMM register. Created with TikZ (LaTeX) with the help of Claude, layout based on slide 17 of the lecture.*