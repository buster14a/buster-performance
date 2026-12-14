# Compiled floating memory operands across 25 kernels

Parent `eb2ca3222` and candidate `7c8e584bc` compiled the original 25 kernels using strict Tier 1, code certification, `-O2 -ffp-contract=on`, and each of the x86-64 and znver5 targets. Both the default and opt-in unrolled configurations ran together in each executable. Every symbol moves by 0, 16, 32 or 48 bytes modulo 64 between executable placements. The four implementations have distinct symbol addresses within each image. Each placement ran three interleaved rounds of every kernel under the Ryzen 7 9700X lock on CPU 2. All 2,400 timed results matched their Clang 23 reference digest. [Compiler PR 3645](https://github.com/buster14a/buster/pull/3645)

Across the 19 vectorizable kernels, unrolled Zen 5 code retired 4.28% fewer instructions. Its geometric-mean change in cycles ranged from −0.29% to +0.16% by placement. The x86-64 unrolled code used 0.45–2.06% fewer cycles. Retired instructions in the six scalar controls were stable.

| Unrolled SAXPY, cycle change | 0 | 16 | 32 | 48 |
| --- | ---: | ---: | ---: | ---: |
| znver5 | +2.46% | +4.07% | +4.86% | +2.66% |
| x86-64 | −12.99% | −9.99% | −14.01% | −10.15% |

The issue's original scalar FMA microbenchmark reached 1.0084 cycles/element. In the compiled Znver5 kernel the packed FMA fold costs cycles at each placement with unrolling enabled. This regression keeps the issue open. The per-kernel table includes output byte equality, individual ns/element and counters, and paired changes at every placement.

Extract `raw.tar.gz`, verify `sha256sum -c images.sha256` and run `bash run.sh` on Benchpress. To analyze the saved runs, execute `python3 summarize.py 2829 receipts objects .`. The summaries use the median of within-round ratios for each kernel and the geometric mean of those medians for each group.
