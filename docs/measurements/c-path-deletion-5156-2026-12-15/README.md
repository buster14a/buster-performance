# Deleting the C compile path from main (#5156): the 9700X's no-regression check

[buster14a/buster#5156](https://github.com/buster14a/buster/issues/5156) deletes the C compile path from `main`: the
tape path, the full pipeline and legacy front ends, Tier 0, all of Tier 1, the IR middle-end and the C front end.
This record checks that the backend toolkit that stays (encoder, assembler, object writer, linkers, executable
writer) builds, passes its tests and runs as fast as it did on the 9700X (`benchpress`, Ryzen 7 9700X), every run
under `~/buster-fast-bench/exclusive.sh`, one hold a run.

- **Base:** main at `8943d389662ccffbc61e7ff01b5182a67ba7f216`.
- **Head:** the branch `claude/sleepy-curie-s72bp4` at `265ce48984dfcf3069ada80db6d73679e9581603`. The branch's
  later commits change only link-foreign's error paths (`ebadbd38`, the deleted C driver's flags), CI, docs and
  notices, plus a merge of main's linker work, so this head stands for the branch's code.
- **Builds:** `./build.sh --config Release` in each tree with the 9700X job's toolchain (`scripts/setup.sh`).

## Results

| | Base | Head |
| --- | --- | --- |
| Release build, clean | 95.6 s, 43 units (longest `main_unit_checker.c` 73.7 s) | 15.6 s, 17 units (longest `main_unit_executable.c` 12.4 s) |
| `build/compiler` | 227,688,048 bytes | 51,232,504 bytes |
| Kept tests (`scripts/kept.tests`, 21 commands, `parallel --jobs 8`) | | 21 passed in 13.9 s, the cross-checks included |

The benchmarks, three rounds with the order alternating, each run pinned to CPU 2 (`benchmark-link --cpus 2
--no-linker-fork`), median of three per line, head/base (`summary.tsv`, from `scripts/summarize.py out`):

| Benchmark | Lines | Geometric mean head/base | Range |
| --- | --- | --- | --- |
| `benchmark-assembler` (total ms) | 1 | 1.009 (1.433 to 1.446 ms) | |
| `benchmark-executable` (every us and ns-per line but the floors) | 163 | 1.000 | 0.916 to 1.063 |
| `benchmark-foreign --linkers` (vector, 1 lane) | 3 | 1.003 | 0.999 to 1.007 |
| `benchmark-link` (link-foreign's lines) | 48 | 1.003 | 0.961 to 1.069 |

The large links (102,400 workers in 512 units) read 0.987 to 1.019 in every mode. The small links (1 worker in 4
units, about 0.4 to 1 ms, mostly the process's start) read 0.975 to 1.069, and the in-process `1 thread` lines of the
dynamic PIE and the shared library 1.014 to 1.022 in all three rounds.

## The small links' start

`scripts/faults.sh` linked a clang-built hello program's object with clang's own lld command line
(`faults/link-args.txt`), 20 runs of each executable under `perf stat`, then one under `perf record -e page-faults -d`:
the base took 122 to 123 page faults, the head 135 to 139 (`faults/stat-*.tsv`), 13 more in the code
(`scripts/classify.py faults`: 7 code faults against 20; the head's 12 in `.text.buster_start`, whose 935 KB now hold
`assemble`'s and `link-foreign`'s start functions).

`scripts/faults2.sh` then copied both executables with `cp`, so that their page caches were written the same way, and
ran the copies alternately: 135.0 faults and 0.630 ms of task-clock for the base, 136.6 faults and 0.538 ms for the
head, 20 runs each (`faults/stat-copies.tsv`). The originals' difference was each file's page cache, not the code; the
head's code faults stay at 20 against 7 (`faults/pfc-*.txt`), which the base's larger page-cache folios may absorb.
Refreshing `cmake/BusterStartOrder.txt` from a 9700X build (the list was traced in a cloud container) is a follow-up.

## Files

- `scripts/`: `setup.sh` (clone, builds), `measure.sh` (tests, benchmarks), `faults.sh` and `faults2.sh`,
  `summarize.py`, `classify.py`, `kept.tests`.
- `out/`: `status.txt`, `base.rev`, `head.rev`, `compilers.sha256`, `compilers.size`, `build-{base,head}.log`,
  `tests-head.log`, each benchmark run's output (`NAME-ARM-ROUND.txt`) and the busiest processes and load inside each
  hold (`inside-*.txt`). No `exclusive.sh` listing of other busy processes was printed.
- `faults/`: `perf stat` lines (faults, task-clock, instructions), `perf script` page faults (`ip,sym,addr`) and
  `readelf -SW` of both executables.
