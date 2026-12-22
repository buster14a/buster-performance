# Wavefront: the type of an expression that is not evaluated (buster#6003)

Main `16318df9b` (the merge base) against buster#6026's `c352889a3`. The PR's head `bae8bf104` merges buster#6027 in, which
changes tests and gates only: its compiler source is the measured one.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.048 ms | 1.0006 | 1.0004 | 0.17% |
| `sqlite3.c` | p16 | 9.067 ms | 1.0006 | 1.0001 | 0.50% |
| `sqlite3.c` | p32 | 9.064 ms | 0.9985 | 1.0030 | 0.14% |
| `sqlite3.c` | p48 | 9.071 ms | 1.0026 | 1.0024 | 0.08% |
| `sqlite3.c` | p1040 | 9.079 ms | 1.0012 | 1.0010 | 0.17% |
| `sqlite3.c` | mean | | 1.0007 | 1.0014 | |
| `shell.c` | p0 | 3.351 ms | 0.9997 | 1.0020 | 0.52% |
| `shell.c` | p16 | 3.352 ms | 1.0016 | 0.9994 | 1.14% |
| `shell.c` | p32 | 3.347 ms | 1.0039 | 1.0046 | 0.22% |
| `shell.c` | p48 | 3.363 ms | 1.0041 | 1.0012 | 0.35% |
| `shell.c` | p1040 | 3.345 ms | 1.0040 | 1.0020 | 0.16% |
| `shell.c` | mean | | 1.0027 | 1.0018 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p48, 1.0041.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,342,524 | 103,347,451 (+0.005%) |
| `sqlite3.c` | `branch-misses:u` | 658,161 | 658,645 |
| `shell.c` | `instructions:u` | 35,830,011 | 35,837,298 (+0.020%) |
| `shell.c` | `branch-misses:u` | 216,441 | 216,194 |

Main's and head's objects are identical in every run.

## Correctness

- `types.py ARMS [FILE]` puts each expression of `expressions.txt` or `expressions-2.txt` in seven contexts (`sizeof`,
  `_Alignof`, `_Generic`, `__typeof__`, `__auto_type`, a static initializer) and compares with clang.
- `fuzz-types.py FIRST LAST ARMS SHOW` compares the size, alignment and `_Generic` type of 40 random nested expressions a
  seed. On seeds 0 to 39, main `c574726fc` had 646 of 1,600 wrong and this change none.
- The paths in both are the session's scratch directory.
