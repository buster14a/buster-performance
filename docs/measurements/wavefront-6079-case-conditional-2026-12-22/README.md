# Wavefront: a `?:` in a case label (buster#6079)

Main `df17369f6` (the merge base) against `164e4a583`, `buster-wf-cc`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.261 ms | 1.0008 | 1.0015 | 0.13% |
| `sqlite3.c` | p16 | 9.251 ms | 0.9974 | 0.9976 | 0.78% |
| `sqlite3.c` | p32 | 9.202 ms | 1.0011 | 1.0002 | 0.24% |
| `sqlite3.c` | p48 | 9.191 ms | 0.9991 | 0.9990 | 0.56% |
| `sqlite3.c` | p1040 | 9.172 ms | 0.9950 | 0.9957 | 2.21% |
| `sqlite3.c` | mean | | 0.9987 | 0.9988 | |
| `shell.c` | p0 | 3.367 ms | 1.0006 | 1.0028 | 0.83% |
| `shell.c` | p16 | 3.352 ms | 1.0012 | 0.9992 | 0.30% |
| `shell.c` | p32 | 3.346 ms | 1.0009 | 1.0027 | 0.25% |
| `shell.c` | p48 | 3.350 ms | 1.0030 | 1.0011 | 0.12% |
| `shell.c` | p1040 | 3.354 ms | 0.9996 | 0.9997 | 0.62% |
| `shell.c` | mean | | 1.0011 | 1.0011 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p48, 1.0030.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,344,872 | 104,355,246 (+0.010%) |
| `sqlite3.c` | `branch-misses:u` | 659,095 | 656,497 |
| `shell.c` | `instructions:u` | 36,099,835 | 36,109,847 (+0.028%) |
| `shell.c` | `branch-misses:u` | 215,610 | 215,022 |

Main's and head's objects are identical in every run. `wf_eval_const_expr_typed_cold` is the only function whose size
differs.

## Correctness

`fuzz-case-labels.py FIRST LAST ARMS SHOW` compares 30 random functions a seed with clang: case labels with nested `?:`,
`c ?: b`, casts, parentheses and ranges, in functions whose labels share the constants' names. On seeds 200 to 349 and 400
to 549 neither of head's compilers has one wrong (9,000 functions each). Before the generator had `c ?: b`, which main
refuses in most places, main's `buster-wf-opt -O2` had 68 of 4,500 wrong on seeds 0 to 149. The paths in it are the
session's scratch directory.
