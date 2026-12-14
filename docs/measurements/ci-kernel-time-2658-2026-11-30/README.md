# Kernel time in the hosted suites, pooled in-process compiles and the draw's CPUs (buster#2658, 29–30 November 2026)

Measurements behind [buster#3765](https://github.com/buster14a/buster/pull/3765). Local runs used a 4-CPU Xeon VM
(@ 2.10 GHz, AVX-512) and CI's toolchain (LLVM 23.1.4).

## Kernel time is a third to a half of the suites' CPU

`log-cpu-split.c` sums the runner's `CPU time U s user, S s system` lines over the 100 logs of
[ci-run-order-2658-2026-11-29](../ci-run-order-2658-2026-11-29/) (`cpu-split.tsv`):

| Row | User | System | System share |
| --- | ---: | ---: | ---: |
| plain (`n`) | 16,049 s | 15,428 s | 49% |
| ASan (`a`) | 20,235 s | 12,719 s | 39% |
| TSan (`t`) | 31,953 s | 23,205 s | 42% |
| MSan (`m`) | 29,359 s | 14,956 s | 34% |

The semantic driver's parts lead every row. In TSan they took 6,090 s of user time and 8,632 s of system time. Next
came the direct path's comparison (981 s and 2,046 s) and the typed postorder parts (3,965 s and 1,560 s).

## The driver's in-process runs

- **Syscalls.** `driver-part1-release-strace-c.txt` is `strace -c` of the driver test's process, part 1 of 16, in
  Release (without a clang server, so clang ran as 1,830 children). It made 285,040 mmaps, 285,064 munmaps, 279,989
  mprotects and 293,530 prlimit64s, about 140 of each per in-process run. 116,630 of the munmaps were of 68,721,573,888
  bytes: 64 GiB arenas.
- **Faults.** By `process-faults.c` (the process's own counts, not its children's):

  | Part 1 of 16 | Wall | Faults | User | System |
  | --- | ---: | ---: | ---: | ---: |
  | Release | 57.6 s | 5.34 M | 5.7 s | 12.2 s |
  | Release, pooled | 56.9 s | 5.34 M | 5.7 s | 11.2 s |
  | TSan | 144.9 s | 33.7 M | 39.0 s | 50.5 s |
  | TSan, pooled, untrimmed | 101.5 s | 8.48 M | 29.6 s | 22.3 s |
  | TSan, pooled and trimmed (the PR) | 107.9 s | 11.0 M | 31.3 s | 25.1 s |

  `driver-part1-tsan-pool-untrimmed.txt` holds the first two TSan runs, with and without the pool.
- **Address space.** `address-space-maps.c`, built with each sanitizer by CI's clang, counts the 64 GiB `PROT_NONE`
  reservations a process holds before the address space refuses one:

  | Build | Reservations |
  | --- | ---: |
  | TSan | 204 (12.75 TiB) |
  | MSan | 445 |
  | ASan | 1,726 |
  | plain | 2,046 |

  An untrimmed pool (256 slots) failed the PR's first queue candidate,
  [46327855035](https://github.com/buster14a/buster/actions/runs/46327855035), at TSan's driver part 6 of 16 ("can't
  reserve type table"). The same part failed 18 checks locally without the trim and passes with it.

## A sanitizer's process start

A tiny file's `-c`, 40 times by fork and exec:

| Build | Wall | User | System | Faults |
| --- | ---: | ---: | ---: | ---: |
| Release | 2.2 ms | 1.6 ms | 0.3 ms | 237 |
| TSan | 19.0 ms | 4.6 ms | 14.0 ms | 7,021 |
| TSan `-dumpversion` | 16.8 ms | 3.4 ms | 13.0 ms | 6,217 |

The TSan and MSan builds are PIEs with about 330,000 relative relocations over 7.4 MB of `.data.rel.ro`.

`test-direct --differential --jobs 4 --direct-floor 260 tests`, 4,951 files and 346 direct compiles in each case:

| Build | Wall | User | System |
| --- | ---: | ---: | ---: |
| TSan, a child executing the compiler per run | 114.7 s | 172.5 s | 262.3 s |
| TSan, in-process workers | 16.6 s | 47.6 s | 15.8 s |
| Release, in-process workers | 4.8 s | 7.1 s | 11.1 s |

## Measured, not kept

- **A pool for test-checker's whole run.** TSan part 6 of 8 took 380.6 s without it and 378.8 s with it. Its one
  unit of 356 s is `check_test_program_x86` (237 s) and `check_test_program_vectors` (85 s), instrumented user time.
- **A pool that keeps and zeroes pages.** It zeroed resident pages (mincore + memset) instead of discarding them.
  Release part 1 went from 5.7 s to 25.5 s of user time and from 12.2 s to 46.3 s of system time, and its faults
  stayed at 5.4 M.

## The draw's CPUs

`draw-46311997032-candidates.tsv` lists the sanitizer pool's 48 candidates of candidate run 46311997032, each with its
verdict and CPU:

| CPU | Qualified | Did not qualify |
| --- | ---: | ---: |
| EPYC 9V74 | 14 | |
| Xeon 8573C | 8 | |
| EPYC 9V45 | 7 | |
| Xeon 8370C | 1 | |
| EPYC 7763 | | 18 |

The collector assigned the 16 items to candidates 1–24 by number: 5 9V45s, 6 9V74s, 4 8573Cs and the 8370C.
