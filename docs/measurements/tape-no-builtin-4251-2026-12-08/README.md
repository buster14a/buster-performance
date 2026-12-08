# `-fno-builtin` to the tape path: G1 and G2 (buster#4251, PR #4499), 2026-12-08

buster#4251's row `-fno-builtin`, `-fno-builtin-NAME` (buster#4243's list 3) takes the two options' terms out of the
driver's gate, so a `-fno-builtin -c` goes to the tape path first. The issue's gate is **G1** for that command (the
tape path faster than the path it leaves on `sqlite3.c`, Lua 5.4.8's 33 units, musl's 1,355 and an empty unit, and its
code not slower) and **G2** (the plain `-c sqlite3.c` count doesn't move).

## What was measured

On benchpress (Ryzen 7 9700X), each step under the 9700X lock on its own, every timed run on CPU 2 with `perf stat`.
The method and inputs are #3820's switch record's (`tape-switch-g1-3820-2026-12-05`) and
`compiler-comparison-2026-11-30`'s, the inputs checked by their hashes (`results/inputs.sha256`).

- **tape**: buster at PR #4499's head, `-fno-builtin -c` (the tape path, then the full pipeline where it leaves a unit).
- **full**: buster at the PR's base, main `cc041060`, `-fno-builtin -c`: the gate sends the command to the full
  pipeline (Tier 0), the path the switch leaves.
- **G2**: `-c sqlite3.c` without the option, head against base.

Each side is a Release build of its own tree (`BUSTER_DEBUG_INFO=0`). Compiles: 11 rounds after a warm-up round
(musl's 5), the two sides alternating first. Programs: speedtest1 (`--size 5 --testset mix1`, the unity file of
`sqlite3.c` and `speedtest1.c`), the musl workload (`compiler-comparison-2026-11-30`'s `musl-bench.c`, linked statically
against each side's libc objects, mallocng by the side, crt by clang) and Lua's five scripts, each side's build of
each, 11 rounds after a warm-up. Every table is the median.

Two runs: `results-0addf681/` at head `0addf681` (the PR's first two commits), and `results/` at head `9b561791`, which
ended G2's move the first run found (below). The scripts are in `scripts/`; `run.sh` runs the series.

## Results (head `9b561791`, `results/summary.tsv`)

The census (`results/census/summary.tsv`): with `-fno-builtin` the tape path wrote `sqlite3.c`, 32 of Lua's 33 units
(`ldump.c` leaves for `-Wsizeof-array-decay`, as it does from main's plain `-c`) and 1,088 of musl's 1,355 (246 of the
267 left for `-Wparentheses`' family); base's `-fno-builtin` wrote none by the tape path. Both sides printed the same
bytes for every corpus, in the census and every round.

### G1: the compile

| `-fno-builtin -c` | full (base) | tape (head) | change | cycles:u |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 129.17 ms | 15.61 ms | **-87.9%** | 586.8 M to 76.1 M |
| Lua's 33 units | 120.75 ms | 38.71 ms | **-67.9%** | 462.6 M to 150.7 M |
| musl's 1,355 units | 1,552.48 ms | 926.20 ms | **-40.3%** | 5,008 M to 2,766 M |
| 500 empty units | 132.31 ms | 72.56 ms | **-45.2%** | 200.4 M to 85.1 M |

### G1: the code

| program | full (base) | tape (head) | change |
| --- | ---: | ---: | ---: |
| speedtest1 | 219.36 ms | 220.16 ms | +0.4% |
| the musl workload | 401.38 ms | 416.10 ms | **+3.7%** |
| Lua `arithmetic` | 57.25 ms | 50.73 ms | -11.4% |
| Lua `calls` | 32.21 ms | 29.39 ms | -8.8% |
| Lua `closures` | 81.34 ms | 81.94 ms | +0.7% |
| Lua `strings` | 58.03 ms | 56.25 ms | -3.1% |
| Lua `tables` | 57.98 ms | 60.73 ms | **+4.7%** |

Every output was the same (`results/quality/`): speedtest1's verification hash, each Lua script's output, the musl
workload's checksum. The first run gave the same picture: speedtest1 +0.5%, musl +4.0%, `closures` +3.6%, `tables`
+5.1%, the others faster.

**The code half doesn't hold**: the musl workload and Lua's `tables` are slower by the tape path's code than by
Tier 0's, speedtest1 and `closures` within a percent. This is buster#4243's "the code half is the hard part": the
tape path's code against Tier 0's, which waits on homes (buster#3820); a switch that lands before them either waits or
goes to the owner.

### G2: the plain compile

| `-c sqlite3.c` | base | head | change |
| --- | ---: | ---: | ---: |
| at `0addf681` (instructions:u) | 170,583,670 | 170,616,855 | +33,185 (+0.019%) |
| at `9b561791` (instructions:u) | 170,583,673 | 170,587,604 | **+3,931 (+0.002%)** |
| at `9b561791` (cycles:u) | 72.66 M | 72.64 M | |
| at `9b561791` (task-clock) | 14.88 ms | 14.90 ms | |

At `0addf681` the driver's query for a function's library marks looked every external name up in the plain library
builtins (`pp_library_builtin`); `9b561791` asks it only of a name the builtins' table knows, as before the change.
What is left, 3.9 K instructions, is the path's new test of the answer once per external symbol.

## Not measured here

The CI's instrumented count (`tools/ci/compile-count.sh`), which the PR's hosted row takes; the frozen corpus's
differential with `-fno-builtin`.
