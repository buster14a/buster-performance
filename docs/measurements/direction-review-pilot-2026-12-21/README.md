# Where the time of build-and-run goes with wavefront, and what a register allocator alone is worth: a container pilot

A pilot behind a review of buster's direction (2026-12-21). It asks two questions no record here answers:

1. Of the time to build a program with `buster-wf-cc` and run it once, how much is the compile?
2. Of the run-time distance between unoptimized code and `clang -O2`, how much do scalar promotion and a global register
   allocator close with no other optimization?

**Not a 9700X record.** A cloud container ran everything: 4 virtual CPUs of an Intel Xeon (Sapphire Rapids features, no
PMU, other tenants), Linux 6.18.44, Ubuntu clang 23.1.8, nothing pinned. Wall times vary by up to 10% between runs of
the same binary. Read the ratios and the instruction counts; the 9700X has to repeat anything a decision rests on.

- **buster:** `main` at `611c17495`, `buster-wf-cc` built as `docs/commands/wavefront.md` says with `-march=native`
  (SHA-256 `2c4728fd5a56…`).
- **SQLite:** 3.54.1's amalgamation from npm's `better-sqlite3` 13.2.0 (`sqlite3.c` SHA-256 `75a4760a7b97…`),
  `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION`; `speedtest1.c` of the same version from sqlite.org (SHA-256
  `bcb4a3123b60…`), database in memory.
- **Lua:** 5.4.8 from lua.org (archive SHA-256 `4f18ddae154e…`), `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`, the five
  scripts of buster's `tests/wavefront/lua/`.
- `scripts/build.sh` has every build command; `bench.py`, `ladder_all.py`, `runlua.py` and `trend.py` are the timers
  (fresh processes, the minimum of the repetitions); `results/` has their output.

## 1. Build and run once (`results/e2e.json`)

`sqlite3.c` and `speedtest1.c` compiled by one compiler, linked by `clang` (GNU ld), `speedtest1 --size 100` run once.
Milliseconds.

| compiler | compile `sqlite3.c` | compile `speedtest1.c` | link | run | compile's share of the total |
| --- | ---: | ---: | ---: | ---: | ---: |
| `buster-wf-cc` | 23.9 | 4.5 | 44.5 | 5,191 | 0.5% |
| `clang -O0` | 1,157 | 66 | 45.2 | 4,683 | 20.6% |
| `clang -O1` | 14,974 | 253 | 45.7 | 2,789 | 84.3% |
| `clang -O2` | 18,507 | 306 | 40.8 | 2,474 | 88.2% |

- With wavefront the build is 73 ms of 5,264 ms, and 44 ms of the 73 are GNU ld (26.5 ms with lld). The compile is
  0.5% of the total; the run is 98.6%.
- wavefront's total is the smallest: 5.26 s against 5.95 s (`-O0`), 18.1 s (`-O1`) and 21.3 s (`-O2`). `clang -O2`'s
  code pays its compile back only if the program then runs for about 17 s of its own time.
- At `--size 5` the run is 252 ms (wavefront) against 115 ms (`-O2`): there too the compile is under a tenth of the run.

Lua, 33 units: wavefront compiles them in 104 ms as 33 processes and 26 ms as one batch (one timing each); the five
scripts then run for 511 ms (section 3).

## 2. Which part of LLVM makes SQLite fast (`results/ladder_all.json`, `results/callgrind_st.txt`)

Every rung links its own `sqlite3.o` against the same `clang -O2` `speedtest1.o`. The rungs start from clang's
unoptimized IR (`-O1 -Xclang -disable-llvm-passes`, so nothing is `optnone`) and add chosen pieces. All 14 binaries
print the same `--verify` hash.

Instructions are callgrind's for `--size 10` (deterministic). Wall time is `--size 100`, the minimum of three runs, in
two sessions half an hour apart; each ratio is to `clang -O2` in the same session.

| `sqlite3.o` from | instructions | to `-O2` | wall, ms | to `-O2` |
| --- | ---: | ---: | --- | --- |
| `buster-wf-cc` | 5.825 G | 2.74 | 4,998; 5,085 | 2.17; 2.15 |
| `clang -O0` | 3.952 G | 1.86 | 4,475; 4,172 | 1.94; 1.76 |
| unoptimized IR, `llc -O0` | | | 4,250; 4,234 | 1.85; 1.79 |
| unoptimized IR, `llc -O2` (no promotion, optimizing backend) | | | 3,939; 3,649 | 1.71; 1.54 |
| `sroa`, `llc -O0` (promotion, FastISel, fast allocator) | 5.162 G | 2.43 | 5,287; 5,000 | 2.30; 2.11 |
| `sroa`, `llc -O0 -fast-isel=false` | | | 5,239; 5,565 | 2.28; 2.35 |
| `sroa`, `llc -O2 -regalloc=fast` | 3.370 G | 1.59 | 3,678; 3,625 | 1.60; 1.53 |
| `sroa`, `llc -O2 -regalloc=basic` | 2.573 G | 1.21 | 3,000; 3,128 | 1.30; 1.32 |
| `sroa`, `llc -O1` | | | 2,945; 2,875 | 1.28; 1.22 |
| `sroa`, `llc -O2` (greedy allocator) | 2.500 G | 1.18 | 2,859; 3,039 | 1.24; 1.28 |
| `sroa, early-cse, simplifycfg, instcombine`, `llc -O2` | | | 2,817; 3,002 | 1.22; 1.27 |
| `clang -O1` | 2.147 G | 1.01 | 2,400; 2,658 | 1.04; 1.12 |
| `clang -O2` | 2.122 G | 1.00 | 2,301; 2,366 | 1.00 |

- **Promotion and a global allocator together are most of it.** `sroa` with the basic allocator and no mid-end pass
  closes 75% of the instructions between `clang -O0` and `clang -O2` (3.952 G to 2.573 G of a 1.830 G gap), and 58% to
  68% of the wall time. From wavefront's code it closes 88% of the instructions.
- **Neither works alone.** Promotion with the fast, block-local allocator is slower than `clang -O0` (2.43 against
  1.86 in instructions): values are spilled and reloaded at every block boundary. The optimizing backend on unpromoted
  code gains a tenth.
- **The whole mid-end is the last 1.2 to 1.3 times.** Everything `-O2` does beyond promotion (inlining, GVN, LICM, the
  loop passes, the vectorizer) takes the instructions from 1.18 to 1.00; `-O1` is already at 1.01.
- **wavefront retires 1.47 times `clang -O0`'s instructions** (5.825 G against 3.952 G) for 1.1 to 1.2 times its wall
  time.

## 3. The same on Lua (`results/lua.json`)

Five scripts, the minimum of five runs each, milliseconds; `L2` is `sroa` and `llc -O2` for all 33 units.

| script | `buster-wf-cc` | `clang -O0` | `L2` | `clang -O1` | `clang -O2` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `arithmetic.lua` | 102.3 | 110.7 | 72.1 | 53.3 | 50.2 |
| `calls.lua` | 51.6 | 63.3 | 33.2 | 30.7 | 29.8 |
| `closures.lua` | 138.3 | 140.5 | 91.9 | 66.5 | 66.4 |
| `strings.lua` | 113.0 | 108.2 | 88.8 | 76.3 | 69.6 |
| `tables.lua` | 106.1 | 112.2 | 71.0 | 60.3 | 58.3 |
| geometric mean, to `-O2` | 1.85 | 1.97 | 1.28 | 1.04 | 1.00 |

`L2` closes 67% of wavefront's distance to `-O2` and `-O1` closes 95%. The five runs take 511 ms with wavefront's
code and 274 ms with `-O2`'s: the difference, 237 ms, is nine times the 26 ms the batch takes to compile.

## 4. Three revisions of the compiler on `sqlite3.c` (`scripts/trend.py`)

`c4a534a18` (2026-12-16), `d5a07e542` (2026-12-19) and `611c17495` (2026-12-21), 60 interleaved rounds, twice. Medians
relative to the first: 1.020 and 1.052 in one run, 1.030 and 1.029 in the other; the minimums disagree in sign
(0.980 and 1.023; 1.038 and 1.053). The container cannot resolve 3%. The 9700X records of those days do: warm user
cycles on the same 542,731 body tokens read 42.02 M at `c4a534a1`
([ceiling review](../wavefront-4961-ceiling-review-2026-12-17/README.md)), 43.65 M at `d5a07e542`
([optimizing path M0](../wavefront-opt-m0-5521-2026-12-19/README.md)) and 44.31 M at `9bd9f8e99`
([#5221](../wavefront-5221-lex-intern-9700x-2026-12-20/README.md)); instructions 97.4 M, 100.9 M and about 101.8 M.
In that time `sqlite3.o`'s `.text` went from 1,593,212 to 1,160,973 bytes.

## Not measured

The tape path's code (deleted in buster#5156), the 9700X, a process a unit under a build tool, `buster-ld` as the
linker, RAD, musl, and any test suite longer than these runs.
