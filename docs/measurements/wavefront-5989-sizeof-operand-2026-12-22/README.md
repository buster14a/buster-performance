# Wavefront: the operand of sizeof (buster#5989)

Main `ea3d7a2d2` (the merge base) against buster#6004's head `c1e6f77f2`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.197 ms | 1.0023 | 1.0005 | 0.29% |
| `sqlite3.c` | p16 | 9.239 ms | 0.9968 | 0.9970 | 1.00% |
| `sqlite3.c` | p32 | 9.363 ms | 0.9913 | 0.9917 | 2.33% |
| `sqlite3.c` | p48 | 9.248 ms | 0.9994 | 0.9991 | 0.23% |
| `sqlite3.c` | p1040 | 9.238 ms | 1.0010 | 0.9968 | 1.02% |
| `sqlite3.c` | mean | | 0.9982 | 0.9970 | |
| `shell.c` | p0 | 3.349 ms | 1.0056 | 1.0011 | 0.26% |
| `shell.c` | p16 | 3.352 ms | 1.0015 | 0.9997 | 0.30% |
| `shell.c` | p32 | 3.343 ms | 1.0044 | 1.0022 | 0.16% |
| `shell.c` | p48 | 3.369 ms | 1.0023 | 0.9969 | 1.14% |
| `shell.c` | p1040 | 3.360 ms | 0.9990 | 0.9982 | 1.40% |
| `shell.c` | mean | | 1.0026 | 0.9996 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p0, 1.0056.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,560,812 | 103,575,608 (+0.014%) |
| `sqlite3.c` | `branch-misses:u` | 660,660 | 661,759 |
| `shell.c` | `instructions:u` | 35,878,699 | 35,889,311 (+0.030%) |
| `shell.c` | `branch-misses:u` | 216,112 | 216,713 |

Main's and head's objects are identical in every run.

## The first version (`first/`)

Commit `a5b54878b` also passed, but took 61,091 more instructions on `sqlite3.c` and 62,752 on `shell.c` (+0.17%), and
`shell.c`'s mean was 1.0061. For `sizeof (expr)` its scan matched the parentheses and tried a type name again, after its
caller had: 251 and 190 calls. `c1e6f77f2` starts after the `)`.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.282 ms | 0.9922 | 0.9912 | 3.32% |
| `sqlite3.c` | p16 | 9.218 ms | 1.0012 | 1.0011 | 0.21% |
| `sqlite3.c` | p32 | 9.245 ms | 1.0010 | 0.9984 | 0.19% |
| `sqlite3.c` | p48 | 9.246 ms | 1.0042 | 1.0003 | 0.10% |
| `sqlite3.c` | p1040 | 9.257 ms | 0.9989 | 0.9987 | 0.89% |
| `sqlite3.c` | mean | | 0.9995 | 0.9979 | |
| `shell.c` | p0 | 3.350 ms | 1.0053 | 1.0025 | 0.23% |
| `shell.c` | p16 | 3.355 ms | 1.0076 | 1.0021 | 0.36% |
| `shell.c` | p32 | 3.340 ms | 1.0067 | 1.0030 | 0.23% |
| `shell.c` | p48 | 3.351 ms | 1.0059 | 1.0038 | 0.27% |
| `shell.c` | p1040 | 3.348 ms | 1.0048 | 1.0021 | 0.26% |
| `shell.c` | mean | | 1.0061 | 1.0027 | |

## Correctness

- `operands.py ARMS` puts the operands of `operands.txt` in eight contexts and compares both compilers with clang.
- `fuzz-operands.py FIRST LAST ARM COUNT` compares 60 random `sizeof` expressions a seed; it takes its generators from the
  expression fuzzer in `../wavefront-5982-index-first-2026-12-22`. The paths in both are the session's scratch directory.
