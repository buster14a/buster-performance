# Tape: initializer overrides logged and resolved at the walk's end (buster#4218, #4203)

The tape path's `-Winitializer-overrides` check (`src/buster/compiler/c_tape_cc.c`) kept each initializer walk's runs
of entries in a sorted list: a binary search and a `memmove` for each jump, 8 × N × (N − 1) bytes moved for N
designators going down. The change appends each run to a log in the walk's order and resolves the log once at the
walk's end: one pass where the runs go down, a radix sort of the runs' starts where they don't, and a radix sort of
every endpoint with union-find sweeps where a braced list or a record's value may meet a run.

- Base: buster `fe606dc70` (main). Change: `ffb9cd9d` on `claude/cool-fermat-jnn670`; the tree measured was
  `fe606dc70` with its diff applied, the same code (its comments were reworded after).
- Input: `gen.c` (`gen asc|desc|rand N`): `int a[] = { [i] = 1, ... };` with N designators at even places, in
  ascending, descending and shuffled order.
- Host: the Ryzen 7 9700X (`benchpress`). Both trees built `BUSTER_HOST_ARCH=znver5 ./build.sh --config Release`
  there, each under its own hold of the lock (`build-both.sh`, `build.txt`). The run (`measure.sh`, `run.sh`) held
  the lock once, after another session's run; `exclusive.sh` listed no busy processes as it took it, and the
  busiest processes before and after were kernel workers under 1% (`perf-9700x.txt`'s head).
- `perf stat -r 50 -e task-clock,cycles,instructions`, pinned to CPU 2, of `compiler -c -w caseN.c -o /dev/null`.
  Before each, the object was written once: its `.comment` says `buster tape` (the path wrote it), no tape bail was
  recorded (`BUSTER_TEST_TAPE_BAILS`), and its `.data` is byte for byte base-ascending's for the same N, every tree
  and order (no `differs:` line in `summary.txt`). Raw output: `perf-9700x.txt`; one line each: `summary.txt`.

Time (task-clock, ms), main → the change:

| N | ascending | descending | shuffled |
| ---: | ---: | ---: | ---: |
| 1,024 | 0.19 → 0.19 | 0.21 → 0.17 | 0.21 → 0.18 |
| 2,048 | 0.21 → 0.20 | 0.32 → 0.20 | 0.33 → 0.22 |
| 4,096 | 0.28 → 0.26 | 0.84 → 0.26 | 0.65 → 0.29 |
| 16,384 | 0.70 → 0.58 | 11.83 → 0.59 | 6.59 → 0.68 |

Instructions, main → the change:

| N | ascending | descending | shuffled |
| ---: | ---: | ---: | ---: |
| 1,024 | 2,237,001 → 2,237,526 | 2,660,025 → 2,168,815 | 2,436,501 → 2,235,644 |
| 2,048 | 3,290,341 → 3,031,430 | 4,869,707 → 3,042,828 | 4,099,148 → 3,198,556 |
| 4,096 | 5,363,613 → 4,930,688 | 11,663,069 → 4,877,172 | 8,552,769 → 5,143,062 |
| 16,384 | 17,224,803 → 15,059,310 | 118,030,366 → 14,911,323 | 68,212,341 → 16,049,168 |

Main's descending compile grew 2.6× from 2,048 to 4,096 designators and 14× from 4,096 to 16,384; the change's
descending compile costs what its ascending one does at every N. Shuffled designators pay the runs' radix sort, about
60 instructions a designator at 16,384. Ascending ones gain too: main's jumps each searched the sorted list.

`compile-count.txt`: the instrumented compile count of the frozen `sqlite3.c` (G2, `tools/ci/compile-count.sh
check`, run in a cloud session against `fe606dc70`): 23,790,914 to 23,791,083, +0.000%, within the half percent.
