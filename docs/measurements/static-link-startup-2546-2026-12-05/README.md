# Static runtime startup in a fresh compiler process

The later replay identifies which mappings faulted and records the final PR revision, further optimizations and independent fixed-list repetitions. [Final measurements](follow-up/README.md)

Issue [#2546](https://github.com/buster14a/buster/issues/2546) compares the first static link in a compiler process with its warm one-worker linker benchmark. This replay used the Ryzen 7 9700X, CPU 2, the shared benchpress lock, and Release compilers built from [the baseline](https://github.com/buster14a/buster/commit/e4cb8961a46ac274f9b52775393eaaa8fcc2889e) and [the candidate](https://github.com/buster14a/buster/commit/4d871ae7333d030f00b9d0ed8142ccc1b82a6279). `source.diff.gz` is the complete tested source difference. Linux 6.18.50-2-lts, glibc 2.44, transparent huge pages `always`. Each executable had its own runtime cache. The archive's actual `hello.c` calls `puts`. The interleaved comparison also includes a distinct `printf` fixture.

## Fixed list and warm comparison

| Median | Baseline | Candidate |
| --- | ---: | ---: |
| Fixed list, whole static build, 31 rounds | 1.6584 ms | 1.5610 ms |
| Fixed list, whole dynamic build, 31 rounds | 1.2292 ms | 1.2306 ms |
| Fresh static link, 11 processes | 0.425 ms | 0.361 ms |
| Snapshot open | 0.049 ms | 0.063 ms |
| Bind and check | 0.199 ms | 0.144 ms |
| Write | 0.176 ms | 0.152 ms |
| Minor faults in the three link stages | 175 | 55 |
| Increase in peak RSS across the stages | 4,828 KiB | 2,688 KiB |
| Fresh dynamic link, 11 processes | 0.056 ms | 0.056 ms |
| Warm direct static link, 1 worker in 4 units | 0.2668 ms | 0.2796 ms |

The fresh static link improved by 15.1%. It still took 0.0814 ms more than the candidate's warm benchmark and 0.067 ms more than the issue's historical 0.294 ms. The warm benchmark uses the copying bind API, excludes the driver's link check and writes a slightly different generated program. The fresh link is the median of each run's sum of `runtime`, `executable` and `write`. Faults and peak-RSS increases are calculated the same way. The isolated fixed list and clocks use the [original harness and fixture](https://github.com/buster14a/buster-performance/tree/c8aeb9c568ffb7398d80da593774de638485b4d8/docs/measurements/whole-build-672-2026-11-12).

## Matched comparison and correctness

A separate rotation ran 48 rounds of two fixtures, three executable kinds, both compilers, with and without stage clocks. The archived static fixture measured 0.4950 ms before and 0.3970 ms after. `interleaved-stages.tsv` includes all 12 combinations. Each plain and instrumented executable matched the baseline byte-for-byte, and all six fixture/kind combinations ran with the expected stdout. The six native suites passed, including binding and snapshot corruption, static, static PIE and dynamic output, and the cross-checks in `scripts/pr-check.tests`.

A second check primed each runtime cache with a program returning 73. Three previously unseen sources exercised an application-provided `puts`, thread-local data, and `qsort` with a callback. All six static and static PIE outputs ran correctly and matched the baseline byte-for-byte. In 15 alternating runs per compiler with an empty cache each time, the median whole-process cost increased from 6.601 to 7.350 ms. The static snapshot grew from 8,812,092 to 9,068,448 bytes. `new-inputs.tsv` includes hashes, sizes and every cold duration. Reproduce it under the lock with `taskset -c 2 python3 new-inputs.py fullcheck` beside the two binaries.

The snapshot writer lays out the startup archive members contiguously, records partial bindings and checks the imported runtime fixups. Each fresh process verifies the selected original bytes and the partial binding, checks current global symbol facts and validates application fixups. Different selections and conflicting definitions keep the existing archive-member path. The driver also reuses available workspace for the single-unit static link and its writer.

## Reproduction

Extract `raw.tar.gz`, then run `python3 scripts/summarize.py results baseline:1 src:4` and `bash scripts/stage-medians.sh results/fullcheck`. The former prints wall times in ms for every fixed-list row and stage medians in ms, faults and KiB. The latter prints times in ms. The raw archive includes command lists, process counters, individual stage-clock outputs, native build and test logs, and the full warm benchmark.

For a new capture, put the scripts and fixtures in one directory with two source checkouts named `baseline` and `src`. Under the host lock, build both with `./build.sh --config Release`. Run `bash replay-primary.sh CHECKOUT MODE RUN` for `prepare`, `fixed`, `clocks` and `warm` in order. The recorded run numbers are 1 for the baseline and 4 for the candidate. Copy the baseline binary to `base` and the candidate to `fullcheck`, then run `bash compare.sh fullcheck fullcheck`. The before/after process listings and lock records accompany each campaign in the archive.
