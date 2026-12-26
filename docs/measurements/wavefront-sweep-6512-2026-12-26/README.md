# Wavefront timing and queue review

26 December 2026 · Ryzen 7 9700X · [Sampling PR #6512](https://github.com/buster14a/buster/pull/6512) · [Queue PR #6515](https://github.com/buster14a/buster/pull/6515)

**Keep one timed job on the machine.** Run build preparation in parallel. Reduce how much work enters the queue and how many sweeps can request hardware at once. The existing 1% gate is sensitive to interference even between different physical cores.

## Physical cores measured under the exclusive lock

Each row did the same work across all eight physical cores. The first row used one core at a time. The others ran independent pinned workers. Negative differences mean the copy labeled head appeared faster. Each comparison used identical compiler binaries on both sides.

| Workers | Time for eight workloads | Throughput | Mean change in SQLite time | Mean change in shell time | Identical-build differences |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 42.484 s | 1.00× | baseline | baseline | −0.022% to +0.789% |
| 2 | 22.517 s | 1.89× | +6.5% | +2.4% | −0.138% to +0.995% |
| 4 | 13.191 s | 3.22× | +24.2% | +21.1% | −0.437% to +1.196% |
| 8 | 8.758 s | 4.85× | +59.8% | +83.6% | −1.028% to +0.374% |

A four-worker SQLite comparison crossed +1% and would have requested a retry. The eight-worker outlier went in the other direction. Both occurred on core 6. The test did not run retries or estimate a final gate failure rate. The largest two-worker difference was +0.99472%, close enough to justify keeping the isolated reference.

### What normalization can correct

For each source separately, multiply the time on core i by (solo CPU 2 time) / (solo core i time). This aligns the solo baselines by definition. Under load the maximum absolute gap from CPU 2 at the same worker count was **2.38% with two, 2.69% with four, and 3.63% with eight**. Even in isolation applying the SQLite correction to the shell left errors up to 1.16%. Multiplying both sides of a comparison by the same correction cancels in the ratio.

| Core | Solo SQLite ms | Solo shell ms | SQLite factor | Shell factor |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 9.03935 | 3.37349 | 0.996176 | 0.996702 |
| 1 | 8.97655 | 3.39059 | 1.003146 | 0.991675 |
| 2 | 9.00478 | 3.36237 | 1.000000 | 1.000000 |
| 3 | 9.00482 | 3.38003 | 0.999995 | 0.994774 |
| 4 | 8.97386 | 3.38726 | 1.003446 | 0.992649 |
| 5 | 9.07391 | 3.38925 | 0.992382 | 0.992066 |
| 6 | 9.19837 | 3.46717 | 0.978954 | 0.969771 |
| 7 | 9.16527 | 3.43933 | 0.982489 | 0.977623 |

The eight cores share 32 MiB of L3 cache, memory bandwidth, and a package power and thermal budget. Cache eviction, memory traffic, boost and process overhead can all contribute. The run did not collect cache-miss, bandwidth or frequency counters. It cannot attribute the slowdowns to any one resource.

**Limits.** One locked run used two related C inputs and one code placement. The width order was fixed. Repeat solo time on CPU 2 changed by −1.28% for SQLite and −0.10% for the shell, so some drift is possible. Comparisons to CPU 2 at widths 2 and 4 can span different groups. None of the observed sibling-busy fractions exceeded 0.489%. CPU 2's sibling was offline. The controller took about 97.5 s after approximately 22 min 48 s waiting and setup. No shared lock settings changed.

[Per-core measurements and corrections](cores/core-calibration.csv) · [Raw groups](cores/groups.tsv) · [Method and verification](REPRODUCE.md)

## Two independent changes

### #6512 — Finish clear first passes early

Each full sweep checks eight corpora at eight placements. The loop can stop on odd rounds 13–23 only if every possible 25-round gate ratio is below 1.0075 and within 0.5 percentage points of the current estimate. The 13th largest and smallest observed times bound each final median regardless of unseen samples. Near the 1% threshold the comparison takes 25 rounds. An initial ratio over 1.01 always gets a full retry with twice as many copies. The retry decides.

A replay of 13 historical sweeps finished 610 of 656 first passes early, kept all 22 retries, and preserved all 678 decisions. All 26 within 0.25 percentage points of the threshold ran in full. Recorded sample time fell from 6,896.44 s to 5,173.49 s (25.0%). For the 64-cell t5 optimizer sweep the estimate fell from 19 min to 12 min 37 s. These estimates exclude queue delays.

### #6515 — Reduce contention before the machine lock

One full and one subset controller per driver may request machine time. Each gives up the machine between holds. Success pauses for one second, failure for 30. Older binaries bypass admission. Linux file locks do not promise first-come, first-served order.

| Simulated arrivals, 13 jobs | Existing mean wait | Proposed mean wait | Existing CI p95 | Proposed CI p95 |
| --- | ---: | ---: | ---: | ---: |
| Simultaneous | 57.18 min | 41.64 min | 1,074 s | 250 s |
| 2 min apart | 43.07 min | 30.20 min | 844 s | 227 s |
| 6 min apart | 22.02 min | 13.20 min | 444 s | 207 s |

This simulation kept all 25 rounds on both sides. The burst mean fell 27.2%, though 21.4% of individual jobs waited longer, by up to 21.3 min. The time to finish all jobs fell from 120.5 to 117.7 min. In a separate model using the shortened samples on both sides, the burst mean fell from 38.42 to 29.88 min. The two percentages have different denominators. Neither represents a measured production speedup.

A local contention test ran 24 controllers for 12 holds each. The observed peak number requesting or holding the machine was 24 with old controllers, 16 with a 50/50 mix, and four with new controllers. Median waits for a separate CI client were 479, 72 and 54 ms respectively, with 20 ms stand-in holds. All four classes made progress. After rollout the most useful quantities to check are actual CI lock wait, oldest waiting sweep per class, hold time and count of remaining old controllers.

[Cell replay](sampling/replay.tsv) · [Queue simulation](queue/simulate-queue.out) · [Standalone simulator](queue/simulate-queue.c)
