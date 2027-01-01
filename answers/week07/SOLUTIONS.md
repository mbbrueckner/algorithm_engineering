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

## Task 03

> Read the article *Intel MMX for Multimedia PCs*.
> Discuss two things you find particularly interesting.

Many multimedia applications like video, audio or 3D graphics perform many similar computations on small data types (e.g. 8-bit pixels).
As a consequence, the majority of the 32/64-bit wide hardware stays unused.
To utilize it effectively, Intel introduced MMX, which packs multiple small values into one 64-bit register (e.g. 8 pixels with 8 bits each) and processes them at the same time (SIMD).
This works completely fine until the computation depends on the individual values.
A normal `if` could never choose the right path for every element in the register.
Therefore, the following two ideas show how branches can be replaced:

1. **Absolute difference with saturating arithmetic**

   In video compression, often just the difference between two consecutive frames is saved, so the absolute difference for each pair of pixels has to be calculated.
   The problem with this is that pixels are unsigned 8-bit numbers, but their difference could actually be negative, which would not fit into the type.
   To avoid nonsense values, the article uses subtraction with saturation, where negative results are set to 0.
   Instead of just computing `a - b`, `b - a` is also computed and the results are combined with a logical OR afterwards.
   This works because at least one of the two results is 0 and `0 OR x = x` applies (e.g. for a = 50, b = 200: `0 OR 150 = 150`).
   With that, 8 pixels can be processed at the same time without branches and without converting to a bigger data type.
   I think this is interesting because saturation is actually meant to avoid overflows, but here it is used to replace an `if`.

2. **Branchless sprite overlay with bit masks**

   The sprite overlay is a technique where a small picture A (e.g. a mouse pointer) is drawn over a background C.
   If a pixel from A has the `clear_color`, the background pixel should be visible instead.
   Usually this would need one `if` per pixel, which is not possible within one SIMD register.
   To solve this, a parallel comparison is used, which produces a mask.
   For each pixel, all bits of this mask are 1 if the pixel equals the `clear_color` and 0 otherwise.
   The result is the expression `(C AND mask) OR (A AND NOT mask)`.
   Therefore, no branching is needed and no branch mispredictions can occur.
   One downside is that both variants have to be calculated every time, which is only worthwhile if the calculation is cheap.
   I think this is interesting because this concept can be transferred to many loops with an `if` in them.

