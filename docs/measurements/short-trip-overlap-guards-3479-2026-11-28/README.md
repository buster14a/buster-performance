# Alias guards before short vectorized loops

[PR 3707](https://github.com/buster14a/buster/pull/3707) at `ae6bdce808a7661c7e42ab2e4caf9cc60f6a19d1` compares the unsigned distance between two contiguous streams against a shared length limit. For two nonempty ranges of L bytes, distance d must lie between L and 2^64−L inclusive. The generated guard tests unsigned d−L ≤ −2L. The vectorizer's trip bound prevents a half-address-space length. This shares lengths among comparisons and reduces live registers before entry to a vector loop.

| Target | Prior candidate total .text | New total .text | Callee-saved pushes in add_i32 |
| --- | ---: | ---: | ---: |
| znver5 | 6,607 bytes | 6,079 bytes | 6 → 0 |
| x86-64 | 2,495 bytes | 2,175 bytes | 6 → 0 |

The prior candidate is `31f0ed3078fee031d487ff3be16c589120f57679`. All 25 functions in the new corpus objects compiled at strict Tier 1 and passed certification. The vectorizer admitted 19 loops on znver5 and six on baseline x86-64. The compiler's vectorizer and unroller suites passed 2,553 and 5,947 checks. The independent modular-distance oracle passed 1,147,535 cases, including wraparound and equality at the range boundaries. The executable oracle compared a byte blend and an integer add with their sequential array updates over 43,602 overlapping-buffer cases per target.

## Short calls

The initial 9700X runs compare the candidate with the parent `a65eb9019` compiled with `--tier1-passes=-vectorize` and with Clang 23. Every one of 625 candidate outputs matched Clang on znver5. In the common harness, short add_i32 calls at lengths 0, 1, 2, 4, 7 and 15 took the same time as the scalar control to the recorded precision. At n=31 the candidate took 0.34 times the scalar control's time. Some other loops still have short-call regressions. At n=4 rgb_to_gray took 1.11 times the scalar control's time, and at n=15 saxpy_f32 took 1.10 times. Qualification remains open.

The array-loop fixtures and digests come from [the original workload](https://github.com/buster14a/buster-performance/tree/8d4254292/docs/measurements/tier1-vectorize-default-2743-2026-11-23/src). Short and full harnesses accept an additional `all` argument that measures every kernel in one invocation. Each kernel reinitializes its inputs before the digest and before timing, using the original calibration and sample count. The five compared configurations are the parent with default vectorization, the same parent with vectorization disabled, both candidate revisions, and Clang -O2. Each complete suite runs pinned to CPU 2 under the Benchpress lock. The included scripts identify the flags, controls and linked image hashes. The x86-64 short runs and the full-size geometric means are pending.
