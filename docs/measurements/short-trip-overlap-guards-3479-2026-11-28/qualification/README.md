# Two-target short and full array suites for #3479

Commit `d25f98e06b47bf2f62211a5e5ec3a1d2fe85c8cd` in [Buster PR 3707](https://github.com/buster14a/buster/pull/3707) includes the grouped RGB check. All 625 short-call results and all 25 full-size results matched both the scalar control and Clang on each target. The four rows below give the geometric mean of the candidate's time divided by the reference's time over the issue's 19 vectorizable kernels. Each full workload processes 8 KB. Both code targets ran on the locked Ryzen 7 9700X, CPU 2.

| Full-size reference | Zen 5 | Baseline x86-64 |
| --- | ---: | ---: |
| Clang -O2 | 1.283 | 1.968 |
| Parent with vectorization enabled | 0.943 | 0.991 |
| Parent with vectorization disabled | 0.083 | 0.647 |
| Issue's historical Tier 1 / Clang ratio | 1.32 | 2.04 |

Against the parent with vectorization disabled, Zen 5 short calls at lengths 0, 1, 2 and 3 took 1.002, 1.012, 1.015 and 1.021 times as long. At length 4 the ratio was 0.933. Every measured length from 4 through 257 was faster in aggregate. The baseline x86-64 ratio was below 1 at all 25 lengths. Individual functions vary more than the aggregate. In particular, the Zen 5 conversion from int32 to float still costs more than scalar on short calls.

The TSV receipts contain kernel name, element count, repetitions, elapsed seconds, the original harness's time metric and output digest. For the short suite the time metric is nanoseconds per call. The full suite reports nanoseconds per element. From this directory, `python3 summarize.py receipts` checks all digests and regenerates `summary.tsv`. The minimum and maximum in that file are individual ratios across the 19 kernels, not a confidence interval. Build flags, source, and the preceding overlap oracle are recorded in the [parent directory](..) and the [matched RGB tests](../grouped-rgb).
