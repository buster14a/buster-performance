# The assembler, disassembler, x86 semantics, target tables and branch sizing deleted: is the linker slower? (buster#5383)

2026-12-18, the 9700X, under the lock, one hold a run.

**Question.** The first piece of [buster#5383](https://github.com/buster14a/buster/issues/5383)
([buster#5387](https://github.com/buster14a/buster/pull/5387)) deletes five components neither the linker nor the
wavefront compiler uses, 45,661 lines. None of the linker's code changes in source, but `build/compiler` gets
smaller (17 units to 14, 43.1 MB to 34.2 MB in a cloud build), so the code that remains is placed elsewhere and its
thread-local variables sit at other offsets. Does a benchmark of the linker get slower?

**Answer.** No. Every benchmark's median ratio is at or under 1, and `benchmark-foreign`, the production linker's
resolution, is at or under 1 on all eight rows.

| Benchmark | Shared rows | Median ratio, head / base | Least | Greatest |
| --- | ---: | ---: | ---: | ---: |
| `benchmark-executable` | 263 | 1.0000 | 0.976 | 1.097 |
| `benchmark-import` | 14 | 0.9967 | 0.941 | 1.009 |
| `benchmark-link --linkers link-foreign` | 60 | 0.9979 | 0.966 | 1.058 |
| `benchmark-foreign` | 8 | 0.9938 | 0.982 | 1.000 |

A row is one timed line of a benchmark's output; its value is the median of the five rounds, and the ratio is the
head's median over the base's. `rows.txt` has all 345. `benchmark-import`'s instruction counts are the same in both
builds on all 14 rows (ratio 1.000).

The rows more than 3% apart:

| Row | Base | Head | Ratio |
| --- | ---: | ---: | ---: |
| `benchmark-executable`, references, the linker's names, 1 a block | 29.6 ns | 32.5 ns | 1.097 |
| the same, 2 and 4 a block | 40.4, 57.4 | 41.8, 59.6 | 1.033, 1.039 |
| `benchmark-executable`, references, a static runtime's mix, 8 and 16 a block | 24.4, 30.2 | 25.4, 32.7 | 1.042, 1.085 |
| `benchmark-executable`, 1 and 64 workers, new file | 2.5, 3.2 | 2.6, 3.3 | 1.040, 1.031 |
| `benchmark-executable`, 180,000 workers, in place | 3,110 | 3,244 | 1.043 |
| `benchmark-import`, libc.so's script | 0.17 µs | 0.16 µs | 0.941 |
| `benchmark-link`, 1 worker in 4 units: one dynamic row, two shared-library rows | | | 1.053 to 1.058 |
| `benchmark-link`, 2,000 workers, one row | 3,066 | 3,164 | 1.032 |
| `benchmark-link`, 102,400 workers, one row | 36,835 | 35,597 | 0.966 |

The references rows are a kernel of `executable_benchmark.c`, a unit of its own whose source did not change, and they
are bimodal from run to run in both builds: the 1-a-block row read 29.6, 32.4, 29.7, 29.4, 29.4 ns over the base's
five rounds and 33.0, 29.7, 29.5, 40.4, 32.5 over the head's (the 16-a-block row the same way: one high round of five
in the base, three in the head). With five rounds a median can land on either mode, so this record does not show
whether the head's rate of the slow mode is higher; it shows that both builds have both modes. The one-worker link
rows are a few of twenty rows of 1 ms links, whose neighbours moved the other way (0.982, 0.987).

## What was run

- **Base**: buster main `88f18be9`. **Head**: `c2f68b2d` on `claude/gracious-dirac-veia9j-5383-assembler`, that main
  with the one commit. Both trees were shipped as `git archive` and built on the 9700X with
  `./build.sh --config Release`, each build under its own hold (15.8 s for 17 units, 15.2 s for 14).
  `build/compiler`'s SHA-256: base `806cf6d525e524bd5fcd616c41198fc7ff6c0de8780290079deb0d9131bc91e2`, head
  `db286cc2b976ddf4943962a6edd7a200061728041c4454c1845509575332ba79`.
- **Runs**: `run.sh`. Five rounds; in each, the four benchmarks in turn, base then head on odd rounds and head then
  base on even ones; every run through `exclusive.sh` on its own (`timeout -k 5 600`). 40 runs, all exit 0
  (`out/status.txt`).
- **Reading**: `awk -f rows.awk out/*.base.?.txt out/*.head.?.txt`; `-v verbose=1` prints every row (`rows.txt`),
  `-v metric=instructions` compares the instruction counts of the rows that print one.
- **Code**: the function-by-function comparison (objdump, addresses normalized) was of the two trees built in a cloud
  container with its own clang, not of these two binaries: 3,617 function instances before, 3,279 after. 92 names'
  code differs as disassembled; with thread-local offsets normalized too (`%fs:` displacements and negative register
  displacements, which also hides a changed stack slot) 10 do, none of them the linker's: `main`, the command
  dispatch, the bake, the encoder's template builders and three of its tests' helpers.

## Files

- `run.sh`: the script as it ran on the 9700X.
- `out/BENCHMARK.ARM.ROUND.txt` and `.err`: each run's output and `exclusive.sh`'s lines; `out/build.*.txt`, the builds.
- `rows.awk`, `rows.txt`: the comparison and its full output.
