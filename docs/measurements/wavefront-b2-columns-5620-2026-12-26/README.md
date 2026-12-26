# B2 column conversion on the Ryzen 7 9700X

[Issue #5620](https://github.com/buster14a/buster/issues/5620) · [Change](https://github.com/buster14a/buster/commit/c0877c86bf785a1cdabfd45f741eb38b97390cad) · [Prototype](https://github.com/buster14a/buster-performance/blob/0b55efa3ffde66032e408af074edb290e29c16d6/docs/measurements/wavefront-direct-columns-5620-kmatch-5678-2026-12-26/README.md)

The new driver used **0.86% less compile time** on the equal-weight mean of the 64 head-to-parent ratios at `-O2`. Each corpus improved on average, from 0.58% on c-testsuite to 1.20% on `raddbg`. SQLite took 1.15% less time. All 64 ratios were below 1.0, with the closest to a tie at 0.9995. No second measurement was triggered. All 3,668 objects compared with the parent were byte-identical.

## What changed

The optimizing driver keeps the instruction and auxiliary rows that other parts of the compiler read. `wf_b2_soa_build_func` reserves the nine aligned columns in one allocation and separates groups of 16 rows using 64-bit and 32-bit permutes. A short group uses masked loads. The type column appends the homes and any extra branch temporaries. Only the suffix of each column needs initialization, even on reused memory.

The parent is `d4857bbebb88a166be6c184e5cadcd216c98a71e`. The measured head is `c0877c86bf785a1cdabfd45f741eb38b97390cad`. They differ only in the B2 header and its self-test. Both ran on `david@benchpress` under the shared lock with Clang 23.1.4 and the project's host flags. The [preparation log](logs/prep.log) ties the parent to its two driver hashes. The object comparison prints those hashes, since the parent binaries were built from a Git archive.

## Correctness

- [All 14 default gates](logs/gates.log) passed in 182.71 seconds, with QEMU required and both parent drivers supplied. The 1,834 objects at each of `-O0` and `-O2` matched the parent byte for byte. The `-O0` driver itself also had the same hash. B2 ran 39,242 functions over 3,127,480 inputs with zero differences from the IR. Address, undefined behavior and leak sanitizers passed.
- [MemorySanitizer and equivalence](logs/msan.log) and [ThreadSanitizer, number and generator tests](logs/tsan.log) passed. The equivalence and calling convention checks use the repository's existing exception lists. The advisory C17 diagnostic location comparison still reports 0/6 on the unchanged `-O0` driver.
- [Csmith](logs/csmith.log) used `wf_opt_diff` with the gate's seeds 1 through 160, known results, object checker and both compilers. The command set `--csmith-include` to the private package directory. The 133 comparable programs matched Clang at each of `-O0`, `-O1`, `-O2` and `-O3`. The reference timed out on 26 and exceeded the unoptimized time limit on one.
- [Host checks](logs/host.log) passed 4,081,248 comparisons of 246 operations and matched the AVX2 and AVX-512 builds on 56 unoptimized objects, 29 optimized objects, 16 diagnostics and the C++ and host selection tests.
- [The M0 runtime and legality suite](logs/m0.log) passed 8 harness self-tests, all 28 kernels, Track 2 correctness and guard pages, the SQLite 3.53.2 speedtest1 verification hash, and 33 Lua units in three link orders on five scripts. M0 compares Wavefront's unoptimized output with Clang. The sweep below measures the optimizing compiler.
- [Development checks](logs/development.log) ran separately in the Cloud workspace. The B2 self-test round-trips both rows for lengths 0 through 65, checks reused storage, homes and a branch temporary across the 64-value boundary, and rejects a short arena. Both host versions passed. Replacing the even 32-bit permute for `alias_id` with the odd one made this test fail on a single row.

## Compile time

Each comparison measures the entire optimizing driver on CPU 2 at `-O2`. Lower ratios favor the change. The two builds each have eight distinct placements of each of the eight checked symbols. [The placement check](logs/sweep-build.log) reports that `wf_handle_directive` and `wf_warp_inactive_if` moved between builds. Read the results across placements together. A first ratio above 1.01 automatically gets a second measurement with twice the copies, and the second ratio decides the gate.

[Manifest](sweep/manifest) · [Raw samples](sweep/raw) · [Exclusive holds](logs/holds.log)

Sweep `f7a5db397846cf8d` measured 25 rounds per cell with four fresh copies per build. Each round ran parent, head, head and parent. The table uses the medians for runs immediately following the same copy. It includes the parent repeat as a control and the largest spread among parent copies. All 64 cells validated against the manifest in 16 exclusive holds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9889 | 0.9868 | 0.9863 | 0.9891 | 0.9927 | 0.9899 | 0.9861 | 0.9883 | **0.9885** | 0.9927 | 0.9997 | 0.91% |
| shell | 0.9894 | 0.9876 | 0.9899 | 0.9886 | 0.9919 | 0.9898 | 0.9870 | 0.9937 | **0.9898** | 0.9937 | 1.0004 | 0.49% |
| lua33 | 0.9954 | 0.9942 | 0.9930 | 0.9931 | 0.9979 | 0.9960 | 0.9905 | 0.9931 | **0.9941** | 0.9979 | 1.0006 | 0.65% |
| musl1336 | 0.9855 | 0.9935 | 0.9982 | 0.9929 | 0.9908 | 0.9979 | 0.9985 | 0.9929 | **0.9938** | 0.9985 | 0.9985 | 1.25% |
| ctest220 | 0.9941 | 0.9924 | 0.9995 | 0.9959 | 0.9900 | 0.9935 | 0.9944 | 0.9940 | **0.9942** | 0.9995 | 1.0010 | 0.99% |
| raddbg | 0.9881 | 0.9868 | 0.9884 | 0.9875 | 0.9883 | 0.9893 | 0.9880 | 0.9874 | **0.9880** | 0.9893 | 1.0007 | 0.72% |
| radbin | 0.9923 | 0.9920 | 0.9938 | 0.9946 | 0.9923 | 0.9923 | 0.9910 | 0.9944 | **0.9928** | 0.9946 | 0.9988 | 0.60% |
| lnk | 0.9874 | 0.9885 | 0.9902 | 0.9905 | 0.9915 | 0.9909 | 0.9886 | 0.9901 | **0.9897** | 0.9915 | 1.0000 | 0.71% |

## Reproduction

The commands below run from a private job directory on the 9700X. The scripts record load average and active processes inside each exclusive hold. The timing program acquires the lock for each hold through [sweep-lock.sh](scripts/sweep-lock.sh). The host supplied the pinned input cache and SQLite 3.53.2 source. The [Debian packages](packages.sha256) for Csmith, its headers and QEMU were verified against the signed trixie index and unpacked under `tools/` without a system install.

1. Put a clean Buster checkout of the measured head in `repo` with `origin/main` set to the parent above. Extract `git -C repo archive origin/main` to `baseline/`. Put this record's `scripts/` in the job directory. Copy `packages.sha256` to `tools/selected` alongside the unpacked `tools/usr/` tree.
2. Run `bash scripts/hold.sh prep 150 prepare` to build the tools and parent drivers and obtain the pinned inputs. [run.sh](scripts/run.sh) gives the build and test commands, including the compiler and target flags.
3. Run `bash scripts/checks.sh` to run the default gates, extended checks and runtime fixtures. Run `bash scripts/sweep.sh` to build and time both revisions with `wf_bench --sweep`.
4. To read the saved samples without contacting the host, run the following from the record directory with `BUSTER` set to the path of the measured checkout. [report.c](scripts/report.c) uses the sweep program's own validator and table printer on the retrieved files.

```sh
clang -O2 -I"$BUSTER/tools/wavefront" scripts/report.c -lm -o /tmp/wf-5620-report
/tmp/wf-5620-report sweep
```
