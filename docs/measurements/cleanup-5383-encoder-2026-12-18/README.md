# The encoder trimmed to what the linker's tests use, four units instead of six: is the linker slower? (buster#5383)

2026-12-18, the 9700X, under the lock, one hold a run.

**Question.** The second piece of [buster#5383](https://github.com/buster14a/buster/issues/5383)
([buster#5391](https://github.com/buster14a/buster/pull/5391)) deletes the encoder's and the object writer's own tests
and benchmarks, the 45 encoder functions nothing kept reaches, and two of `build/compiler`'s six units (9,189 lines).
The linker's source does not change, but `build/compiler` gets smaller (39.2 MB to 33.4 MB here, 14 compiled units to
10) and everything in it moves. Does a benchmark of the linker get slower?

**Answer.** Not the linker. Every benchmark's median ratio is 1.000, and `benchmark-foreign`, the production linker's
resolution, is within 0.984 to 1.005 on all eight rows. Three groups of `benchmark-executable`'s kernel rows read
slower in the head in every round, with the same instructions in both binaries; one follows the benchmark unit's
placement, the other is a slow mode of those rows that this record does not explain (below).

| Benchmark | Shared rows | Median ratio, head / base | Least | Greatest |
| --- | ---: | ---: | ---: | ---: |
| `benchmark-executable` | 263 | 1.0000 | 0.875 | 1.182 |
| `benchmark-import` | 14 | 1.0000 | 0.975 | 1.125 |
| `benchmark-link --linkers link-foreign` | 60 | 1.0007 | 0.919 | 1.064 |
| `benchmark-foreign` | 8 | 1.0004 | 0.984 | 1.005 |

A row is one timed line of a benchmark's output; its value is the median of the five rounds, and the ratio is the
head's median over the base's. `rows.txt` has all 345. `benchmark-import`'s instruction counts are the same in both
builds on all 14 rows.

The rows more than 3% apart:

| Row | Base | Head | Ratio |
| --- | ---: | ---: | ---: |
| `benchmark-executable`, patch kernels, 64 KB, "a branch on the kind" | 0.462 ns | 0.546 ns | 1.182 |
| `benchmark-executable`, unwind tables, two CIEs, 4 FDEs an atom: count and entries, with an LSDA in 16 and with none | 5.009, 6.734, 4.885, 6.609 ns | 5.384, 7.096, 5.288, 6.988 ns | 1.054 to 1.082 |
| `benchmark-executable`, 1 and 64 workers, unwind tables, count | 3.961, 1.024 ns | 4.316, 1.076 ns | 1.090, 1.051 |
| `benchmark-executable`, chunk hash, 256 KB in pieces of 100 bytes | 24,692 | 23,936 | 0.969 |
| `benchmark-executable`, references, the linker's names, 4 a block | 59.3 ns | 57.5 ns | 0.969 |
| `benchmark-executable`, 1 worker in place; 64 workers, new file; 180,000 workers in place | 0.8, 3.3, 3,203 | 0.7, 3.2, 3,058 | 0.875, 0.970, 0.955 |
| `benchmark-import`, libc.so's script | 0.16 µs | 0.18 µs | 1.125 |
| `benchmark-link`, 1 worker in 4 units: three rows | | | 0.919, 0.969, 1.061 |
| `benchmark-link`, 2,000 workers: two rows | | | 0.967, 1.064 |

The last five lines are single rows of microsecond-scale work whose neighbours moved the other way. The first three
are the same in every round, so they got their own runs.

## The rows that are slower in every round

The functions these rows time are the same in the two measured binaries, instruction for instruction (objdump of
both, addresses and thread-local offsets normalized): `executable_benchmark_kinds` (515 instructions),
`executable_eh_frame` (185), `executable_eh_frame_walk` (327) and `executable_eh_frame_entries` (173), the copies in
the benchmark's own unit. Each sits 32 bytes further into its 64-byte line in the head (`executable_benchmark_kinds`
starts at 32 mod 64 in the base and at 0 in the head; `executable_eh_frame` at 16 and at 48).

**"A branch on the kind" follows that placement.** `run2.sh` linked the head's benchmark unit 0, 16, 32 and 48 bytes
later (`./build.sh shifts`) and ran `benchmark-executable --only kernels` three times each:

| Placement of the head's unit | 0 (as measured) | 16 | 32 (the base's line offset) | 48 |
| --- | ---: | ---: | ---: | ---: |
| "a branch on the kind", ns a fixup, three rounds | 0.550, 0.546, 0.545 | 0.726, 0.730, 0.730 | 0.459, 0.486, 0.458 | 0.460, 0.465, 0.457 |

The base read 0.461 to 0.468 and the head 0.546 in all five rounds of the whole benchmark. This row is a variant the
benchmark compares `executable_patch_pc32` with, not the linker's code.

**The unwind rows have a slow mode about 8% above the fast one, and the head is in it more often.** The two-CIE,
4-FDEs-an-atom rows (`two CIEs, no LSDA`, count; the others move with it):

| Runs | Base | Head |
| --- | --- | --- |
| Whole benchmark, five rounds (`out/`) | 4.872, 4.882, 4.885, 4.902, 4.892 | 5.278, 5.295, 5.288, 5.315, 5.281 |
| `--only unwind`, six rounds (`run3.sh`, `out3/`) | 4.897, 4.877, 4.907, 4.875, 4.973, 4.875 | 5.281, 5.279, 4.909, 4.899, 5.281, 5.291 |
| `--only unwind`, `setarch -R`, four rounds (`run4.sh`, `out4/`) | 4.895, 4.875, 4.880, 4.902 | 4.904, 5.291, 5.293, 5.296 |
| `--only unwind`, the head's unit 0, 16, 32, 48 bytes later, three rounds each (`out2/`) | | 5.247, 4.931, 5.320; 4.870, 5.357, 5.256; 5.269, 5.288, 4.892; 5.256, 5.293, 5.303 |

So: the head reads either 4.9 or 5.3 ns from one process to the next, at every placement of the unit and with address
randomization off; the base read 4.9 in all 15 of its runs on this row (its sibling row with an LSDA in 16 read
5.491 once, in the first `setarch -R` round, against 5.0 otherwise). What this shows: the slow mode is not the
instructions (identical), not the unit's offset in its cache line (all four have both modes) and not where the
kernel puts a run's addresses (`setarch -R` has both). What it does not show: the cause, and whether the base would
reach the slow mode in a longer series. Whatever differs between two runs of one binary with fixed virtual addresses
is left: the physical pages a run gets is the candidate, untested.
[buster#5392](https://github.com/buster14a/buster/issues/5392) has the row and these numbers. The whole links that
count unwind tables (`benchmark-link`, `benchmark-foreign`) do not show it.

## What was run

- **Base**: `c2f68b2d`, the head of buster#5387 (merged as `c9c35ebc`). **Head**: `e034edc2` on
  `claude/gracious-dirac-veia9j-5383-encoder`, that commit with the one commit. Both trees were shipped as
  `git archive` and built on the 9700X with `./build.sh --config Release`, each build under its own hold (15.2 s for
  14 units, 14.8 s for 10). `build/compiler`'s SHA-256: base
  `3a67ac2cdfb425e4aa734e5c3cc35e2a2539f927b2245aa09125a3e8d457c81d`, head
  `01565f614d6ff8f8d1a96cb48d09f4cc8991ab4f3447531a3b73b61948da0fcd`.
- **Runs**: `run.sh`. Five rounds; in each, the four benchmarks in turn, base then head on odd rounds and head then
  base on even ones; every run through `exclusive.sh` on its own (`timeout -k 5 600`). 40 runs, all exit 0
  (`out/status.txt`). Then `run2.sh` (the four placements, 24 runs), `run3.sh` (12) and `run4.sh` (8), all exit 0.
- **Reading**: `awk -f rows.awk out/*.base.?.txt out/*.head.?.txt`; `-v verbose=1` prints every row (`rows.txt`),
  `-v metric=instructions` compares the instruction counts of the rows that print one.
- **Code**: the function-by-function comparison of the whole executable (objdump, addresses and thread-local offsets
  normalized) was of the two trees built in a cloud container with its own clang: 3,279 function instances before,
  3,139 after; 68 names gone; 14 names' code differs (`main`, `main_command`, the test and benchmark entry points
  that lost calls, the encoder's initializer and template builder, `bake_build`), none of them the linker's. The
  four functions above were compared in the two measured binaries themselves, copied off the host.
