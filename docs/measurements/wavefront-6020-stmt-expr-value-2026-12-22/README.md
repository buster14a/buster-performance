# Wavefront: the value of a statement expression that ends in a compound literal (buster#6020)

Main `33c9b2e17` (the merge base) against buster#6037's head `a87af8a63`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.108 ms | 1.0006 | 0.9997 | 0.35% |
| `sqlite3.c` | p16 | 9.065 ms | 1.0010 | 0.9982 | 0.45% |
| `sqlite3.c` | p32 | 9.080 ms | 1.0021 | 0.9982 | 0.44% |
| `sqlite3.c` | p48 | 9.096 ms | 0.9958 | 0.9974 | 0.62% |
| `sqlite3.c` | p1040 | 9.068 ms | 1.0030 | 0.9989 | 0.28% |
| `sqlite3.c` | mean | | 1.0005 | 0.9985 | |
| `shell.c` | p0 | 3.373 ms | 0.9963 | 0.9989 | 1.13% |
| `shell.c` | p16 | 3.341 ms | 1.0055 | 1.0035 | 0.18% |
| `shell.c` | p32 | 3.343 ms | 1.0050 | 1.0010 | 0.22% |
| `shell.c` | p48 | 3.351 ms | 1.0025 | 1.0031 | 0.12% |
| `shell.c` | p1040 | 3.345 ms | 1.0005 | 1.0040 | 0.22% |
| `shell.c` | mean | | 1.0020 | 1.0021 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p16, 1.0055.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,897,674 | 103,897,999 (+0.0003%) |
| `sqlite3.c` | `branch-misses:u` | 661,345 | 657,345 |
| `shell.c` | `instructions:u` | 35,980,930 | 35,986,333 (+0.015%) |
| `shell.c` | `branch-misses:u` | 216,517 | 215,516 |

Main's and head's objects are identical in every run.

## The first version (`first/`)

Commit `27c22d06b` against main `b5111f088` also passed, but took 44,613 more instructions on `shell.c` (+0.124%): it walked
each statement expression from its start, and glibc's `assert` is one. The head searches back to the last `;` at the block's
depth and walks forward from there, only when it passed a `}`.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.157 ms | 0.9976 | 1.0013 | 0.13% |
| `sqlite3.c` | p16 | 9.103 ms | 0.9993 | 1.0000 | 0.34% |
| `sqlite3.c` | p32 | 9.056 ms | 0.9997 | 1.0003 | 0.32% |
| `sqlite3.c` | p48 | 9.111 ms | 0.9961 | 0.9977 | 1.16% |
| `sqlite3.c` | p1040 | 9.077 ms | 1.0031 | 1.0013 | 0.25% |
| `sqlite3.c` | mean | | 0.9992 | 1.0001 | |
| `shell.c` | p0 | 3.366 ms | 1.0011 | 0.9993 | 0.42% |
| `shell.c` | p16 | 3.343 ms | 1.0023 | 1.0013 | 0.62% |
| `shell.c` | p32 | 3.342 ms | 1.0036 | 1.0028 | 0.54% |
| `shell.c` | p48 | 3.353 ms | 1.0059 | 1.0031 | 0.31% |
| `shell.c` | p1040 | 3.349 ms | 1.0020 | 1.0026 | 0.24% |
| `shell.c` | mean | | 1.0030 | 1.0018 | |

## The second version (`second/`)

Commit `a3bd9ff08`, before the review: the same scan, with the typer and the lowering each deciding what the last statement is.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.116 ms | 0.9991 | 0.9990 | 0.44% |
| `sqlite3.c` | p16 | 9.052 ms | 1.0013 | 1.0017 | 0.26% |
| `sqlite3.c` | p32 | 9.057 ms | 1.0002 | 1.0015 | 0.17% |
| `sqlite3.c` | p48 | 9.088 ms | 0.9987 | 0.9987 | 0.19% |
| `sqlite3.c` | p1040 | 9.069 ms | 1.0001 | 0.9993 | 0.37% |
| `sqlite3.c` | mean | | 0.9999 | 1.0000 | |
| `shell.c` | p0 | 3.365 ms | 0.9999 | 1.0015 | 0.26% |
| `shell.c` | p16 | 3.339 ms | 1.0027 | 1.0024 | 0.30% |
| `shell.c` | p32 | 3.355 ms | 1.0009 | 0.9981 | 1.25% |
| `shell.c` | p48 | 3.357 ms | 1.0031 | 1.0022 | 0.23% |
| `shell.c` | p1040 | 3.345 ms | 1.0042 | 1.0014 | 0.34% |
| `shell.c` | mean | | 1.0022 | 1.0011 | |

## Correctness

- `types.txt` is a list for `types.py` of the record `wavefront-6003-expr-types-2026-12-22`: the types of such expressions.
- `values.py ARMS [FILE]` puts each expression of `expressions.txt` or `expressions-2.txt` in nine places and compares the
  result with clang. The rows with `return` are buster#6035, which is on main too.
- `fuzz-values.py FIRST LAST ARMS SHOW` compares 30 random functions a seed, of nested statement expressions.
- The paths in both are the session's scratch directory.
