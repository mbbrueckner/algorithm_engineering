# Week 8 exam assignments

## Task 01

> Select one slide from the lecture, research more about the topic, and report on it.

**How to Partition a Single Vector With AVX2 Intrinsics (Slide 18)**

When sorting an array with Quicksort, the main part of the computational work is partitioning the array.
In the standard approach, the algorithm picks a pivot, splits the array into ≤ pivot and > pivot and goes on like this recursively.
With random data and good pivots, the branch predictor is right only roughly 50% of the time, and each error costs around 15-20 cycles because the work in the pipeline has to be discarded.
In comparison to that, the code on slide 18 partitions 8 integers at once and without any branches.
First of all, `__m256i compared = _mm256_cmpgt_epi32(curr_vec, pivot_vec);` compares 8 integers (`curr_vec`) to the pivot (`pivot_vec`) and returns a 256-bit mask, where each integer gets 32 one-bits if it is > pivot or 32 zero-bits otherwise.
Then `int idx = _mm256_movemask_ps(reinterpret_cast<__m256>(compared));` takes the highest bit of each element in the mask and packs these 8 bits into a normal integer to continue calculating as a scalar.
`int amount_gt_pivot = _mm_popcnt_u32((idx));` determines how many ones are in `idx` (i.e. how many elements have to be on the right side of the pivot).
Finally, `curr_vec = _mm256_permutevar8x32_epi32(curr_vec, permutation_masks[idx]);` permutes the vector, so that all elements > pivot are on the right and the rest is on the left.
`permutation_masks[idx]` is an access to a precalculated lookup table, where `idx` is directly used as the index.
Since 8 bits only allow 2^8 = 256 different masks, the table stores one permutation for every possible case and only needs 256 * 32 bytes = 8 KiB, which fits into the L1 cache.
Each entry contains the positions of the elements ≤ pivot first, followed by the positions of the elements > pivot.

The vector is now partitioned but not sorted.
To sort a whole array, this function is applied to all of its vectors, and the resulting parts are partitioned recursively until they are small enough for a sorting network.

The key idea is that the unpredictable branch is replaced by a table lookup, so the same instructions are executed for every input.
Slide 15 shows the effect for the complete sorting algorithm: compared to `std::sort`, the branch misses per integer drop from 12.78 to 0.07 and the cycles from 341 to 35.
A limitation is that the lookup table grows exponentially with the number of elements per vector.

## Task 02

> What do the metrics latency and throughput tell you about the performance of an intrinsic function?

The latency of a function defines how many cycles the CPU needs until its result is available.
It is crucial when operations are dependent on each other, since it tells us how long the next operation has to wait for the result of the previous one.

Throughput, on the other hand, specifies how many cycles it takes until the next intrinsic of the same kind can start, so a lower value is better.
It is crucial when operations are independent of each other, since the CPU can then overlap their execution.

`_mm256_fmadd_ps`, for example, has a latency of 4 and a throughput of 0.5 on the Skylake architecture.
So on dependent operations, the CPU outputs one FMA every 4 cycles, and on independent ones two FMAs every cycle.
To exploit this when summing up variables, 4/0.5 = 8 independent accumulators are needed.
It is also important to note that these measurements are highly dependent on the exact architecture.

**Buckets fitting into vector registers**

The paper improves fingerprints even further by dividing the table into buckets.
One bucket contains as many fingerprints as fit into one vector register, and the associated key-value pairs.
With that, a whole bucket can be checked with a single vector comparison, and the fingerprints are always aligned.

I think the overflow flag is especially interesting.
It stores whether a key already didn't fit into a bucket in the past.
If the flag is not set, the search can be finished directly after this bucket, even if the bucket is full.
Without buckets, one must search further until finding the key or an empty slot.
At 70% load factor, this approach is on average 2.28 times faster than scalar linear probing, but it is not always the best: on the Power CPU at 90% load factor, it is slightly slower than the fingerprints without buckets (0.95 times the throughput).
One reason is that Power has no movemask instruction, which is the same operation used on slide 18 in Task 01.