# The uncalled `-l` import removed: does the toolkit's speed change? (buster#5341)

2026-12-17, the 9700X, under the lock, one hold a run.

**Question.** [buster#5341](https://github.com/buster14a/buster/issues/5341)'s second part deletes three exported
entry points of the linker that nothing has called since buster#5156 (`runtime_discover_inputs`,
`runtime_libraries_import`, `runtime_libraries_import_options`) and the 17 functions only they reached. Their home
unit emitted them, so the change takes 25 KB out of `build/compiler`'s `.text` and moves the code after them. Does a
benchmark of the code that is left get slower?

**Answer.** No. The instruction counts the benchmarks print are the same in both builds (16 of `benchmark-import`'s
19 rows to the digit, the other three within 0.006%; every row of the other three benchmarks that prints one). The
times move with the code's new place, both ways, and each benchmark's median ratio is within 0.4% of 1.

| Benchmark | Rows | Median ratio, head / base | Least | Greatest |
| --- | ---: | ---: | ---: | ---: |
| `benchmark-executable` | 263 | 1.0018 | 0.842 | 1.039 |
| `benchmark-import` | 19 | 1.0038 | 0.964 | 1.188 |
| `benchmark-link --linkers link-foreign` | 60 | 1.0001 | 0.958 | 1.044 |
| `benchmark-foreign` | 8 | 0.9994 | 0.986 | 1.007 |

A row is one timed line of a benchmark's output; its value is the median of the five rounds, and the ratio is the
head's median over the base's. `rows.txt` has all 350.

The rows that moved most are the same instructions at a different IPC, stable over the five rounds:

| Row | Base | Head | Ratio | Instructions |
| --- | ---: | ---: | ---: | --- |
| `benchmark-import`, libc.so.6's exports' index, lookups | 5.20 µs | 6.18 µs | 1.188 | 60.07 a lookup in both; IPC 6.64 and 5.46 |
| `benchmark-import`, the runtime's objects | 67.37 µs | 70.94 µs | 1.053 | 230.30 a record in both; IPC 4.33 and 4.11 |
| `benchmark-import`, the program's objects | 596.11 µs | 574.87 µs | 0.964 | 60.98 a record in both; IPC 4.59 and 4.72 |
| `benchmark-executable`, a branch on the kind (64 KB) | 0.545 ns | 0.459 ns | 0.842 | |

So the change has no cost of its own; where a loop lands is worth up to a few percent on a row either way, as other
records here have found for changes that move code.

## What was run

- **Base**: buster main `ee862e14`. **Head**: `f432a12d` on `claude/gracious-dirac-veia9j-5341-entries`, that main
  with the one commit. Both trees were shipped as `git archive` and built on the 9700X with
  `./build.sh --config Release`, each build under its own hold (16.1 s each). `build/compiler`'s SHA-256: base
  `38be40118aaabbb3a49d1c019da70fdd8e75974dd9b29a0db3b3ac809b32c8be`, head
  `1f6ef83f01c7d0a38cf9b164ef8ecd561e5d07bdb90aa528f3267ddafda79fd2`.
- **Runs**: `run.sh`. Five rounds; in each, the four benchmarks in turn, base then head on odd rounds and head then
  base on even ones; every run through `exclusive.sh` on its own (`timeout -k 5 600`). 40 runs, all exit 0
  (`out/status.txt`). Other sessions' holds ran between them; `exclusive.sh` listed no busy process at any grant
  (the `.err` files hold only the waits).
- **Reading**: `awk -f rows.awk out/*.base.?.txt out/*.head.?.txt` prints the rows more than 3% apart and each
  benchmark's summary; with `-v verbose=1`, every row (`rows.txt`).

A first attempt with `benchmark-link`'s default linkers (GNU ld, lld, mold and wild beside link-foreign, about two
minutes a run) was stopped after one run: the foreign linkers' times say nothing about this change.

## Files

- `run.sh`: the script as it ran on the 9700X.
- `out/BENCHMARK.ARM.ROUND.txt` and `.err`: each run's output and `exclusive.sh`'s lines.
- `rows.awk`, `rows.txt`: the comparison and its full output.
