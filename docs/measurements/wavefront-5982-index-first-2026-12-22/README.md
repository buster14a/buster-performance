# Wavefront: subscripts with the index first (buster#5982)

Main `0d0c5760b` (the merge base) against buster#5990's head `dced6b704`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.113 ms | 0.9975 | 1.0013 | 0.36% |
| `sqlite3.c` | p16 | 9.094 ms | 1.0005 | 0.9986 | 0.51% |
| `sqlite3.c` | p32 | 9.130 ms | 0.9953 | 0.9964 | 1.32% |
| `sqlite3.c` | p48 | 9.114 ms | 1.0003 | 1.0010 | 0.14% |
| `sqlite3.c` | p1040 | 9.088 ms | 1.0000 | 1.0020 | 0.19% |
| `sqlite3.c` | mean | | 0.9987 | 0.9999 | |
| `shell.c` | p0 | 3.358 ms | 1.0034 | 1.0015 | 0.91% |
| `shell.c` | p16 | 3.344 ms | 1.0008 | 1.0023 | 0.27% |
| `shell.c` | p32 | 3.341 ms | 1.0010 | 1.0017 | 0.24% |
| `shell.c` | p48 | 3.363 ms | 0.9972 | 0.9990 | 0.75% |
| `shell.c` | p1040 | 3.357 ms | 0.9991 | 0.9995 | 0.27% |
| `shell.c` | mean | | 1.0003 | 1.0008 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p0, 1.0034.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,547,889 | 103,560,372 (+0.012%) |
| `sqlite3.c` | `branch-misses:u` | 661,969 | 661,263 |
| `shell.c` | `instructions:u` | 35,873,753 | 35,878,708 (+0.014%) |
| `shell.c` | `branch-misses:u` | 216,870 | 216,562 |

Main's and head's objects are identical in every run.

`fuzz-expressions.py FIRST LAST ARM COUNT` compares 60 random expressions a seed, with nested subscripts in both orders,
with clang; `fuzz-programs.py FIRST LAST ARMS` does the same for whole functions that also store through them.
