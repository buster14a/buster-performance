# Displaced scaled integer sums on Zen 5

[Buster PR #3709](https://github.com/buster14a/buster/pull/3709) folds a scale of 2, 4 or 8 and a signed 32-bit displacement into one LEA, with an optional base. This record compares dependent 64-bit instruction sequences and captures both new index-only operand rows from the native instruction-model generator.

| Arithmetic | Before cycles/result | After cycles/result | Before instructions/result | After instructions/result |
| --- | ---: | ---: | ---: | ---: |
| base + 2*index + 12 | 2.002 | 2.002 | 2.063 | 1.063 |
| base + 4*index + 12 | 2.002 | 2.002 | 2.063 | 1.063 |
| base + 8*index + 12 | 2.002 | 2.002 | 2.063 | 1.063 |
| 2*index + 12, duplicated index | 2.002 | 2.002 | 2.063 | 1.063 |
| 4*index + 12 | 2.002 | 1.002 | 2.063 | 1.063 |
| 8*index + 12 | 2.002 | 1.002 | 2.063 | 1.063 |
| 2*index + 12, index-only versus duplicated | 2.002 | 1.002 | 1.063 | 1.063 |

Each entry is the median of five runs per sequence on the project Ryzen 7 9700X. Each round alternates which side runs first. The loops contain 32 dependent arithmetic results repeated four million times, with the loop counter and branch included. The denominator is 128 million results. All pairs produced the same result. For the first three rows the dependency is through the base. The next three compare shift plus LEA with a single LEA. The last row directly compares the two possible single-instruction encodings of the doubled index.

Buster selects scaled-index-only for all three index-only scales. For scale 2, using one register as both base and index saves three encoding bytes but takes two cycles on this dependency chain. Folding the displacement with an independent index and dependent base doubles useful results per retired arithmetic instruction at equal latency.

The fixed-point model generator reported 256 for both latency and index latency and 44 for reciprocal throughput (units of 1/256 cycle) on both 32-bit and 64-bit index-only LEA rows. The raw output includes the generated table and the underlying independent, index-dependent and mixed chains. All 2,131 model rows are complete. The selector ran 1,530,065 checks with zero failures and zero uncovered fixture operators. The model harness built and executed 28,630 programs.

The measured compiler source is parent `a65eb9019c326c6b221304f3c32a6dfb0909df12` plus PR #3709, final commit `1e9987e57ad1ed0065f4abda270df692fa5d6601`. The pinned Clang 23.1.4 compiled both microbenchmarks. Run the two shell scripts on benchpress to reproduce the dependency timings. The model comes from `measure-x86-zen5 --missing --table` with the two new cases absent from the checked-in generated table. For functional checks, compile `kernels.c` with the PR compiler using `--tier1 --tier1-strict --verify -O2 -march=znver5` or `-march=x86-64`, link it to `driver.c` with Clang, and execute. Each target checked six functions on 100,000 inputs and produced checksum `a280a09c6fd9745a`.
