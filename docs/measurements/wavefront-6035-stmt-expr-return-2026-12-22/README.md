# Wavefront: a return in a statement expression (buster#6035)

Main `f28430df7` (the merge base) against buster#6053's `a6f7d5752`. The commit after it, `66c8501e6`, changes only
fixtures and the gates' lists: its compiler source is the measured one.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.242 ms | 1.0002 | 1.0041 | 0.42% |
| `sqlite3.c` | p16 | 9.186 ms | 0.9965 | 0.9979 | 0.44% |
| `sqlite3.c` | p32 | 9.137 ms | 1.0002 | 1.0015 | 0.17% |
| `sqlite3.c` | p48 | 9.154 ms | 1.0005 | 1.0002 | 0.18% |
| `sqlite3.c` | p1040 | 9.170 ms | 0.9995 | 0.9997 | 0.12% |
| `sqlite3.c` | mean | | 0.9994 | 1.0007 | |
| `shell.c` | p0 | 3.356 ms | 1.0013 | 1.0030 | 0.18% |
| `shell.c` | p16 | 3.352 ms | 1.0002 | 1.0017 | 0.40% |
| `shell.c` | p32 | 3.353 ms | 0.9999 | 0.9988 | 0.55% |
| `shell.c` | p48 | 3.350 ms | 1.0022 | 1.0010 | 0.23% |
| `shell.c` | p1040 | 3.348 ms | 0.9984 | 1.0004 | 0.26% |
| `shell.c` | mean | | 1.0004 | 1.0010 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p48, 1.0022.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,902,022 | 103,902,030 |
| `sqlite3.c` | `branch-misses:u` | 659,482 | 659,587 |
| `shell.c` | `instructions:u` | 35,989,782 | 35,990,229 (+0.001%) |
| `shell.c` | `branch-misses:u` | 215,160 | 215,780 |

Main's and head's objects are identical in every run.

## Correctness

- `fuzz-returns.py FIRST LAST ARMS SHOW` compares 30 random functions a seed with clang: returns under every kind of
  statement in nested statement expressions, from functions of eight return types. On seeds 0 to 19 main has 25 of 600
  wrong and head none.
- `goto-leak.py ARM...` shows what a `goto` out of a statement expression leaves on the stack (buster#6051): 16 bytes each
  time on main and on head.
- The paths in both are the session's scratch directory.
