# Wavefront: static initializers and string literal elements (buster#5979)

Main `a96c65cfe` (the merge base) against buster#5986's head `9a9a343b6`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 (`build.sh`), then stripped. `hashes.txt` has
  their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.182 ms | 1.0009 | 0.9994 | 0.35% |
| `sqlite3.c` | p16 | 9.166 ms | 1.0040 | 1.0007 | 0.35% |
| `sqlite3.c` | p32 | 9.160 ms | 1.0054 | 1.0012 | 0.27% |
| `sqlite3.c` | p48 | 9.165 ms | 1.0038 | 1.0003 | 0.69% |
| `sqlite3.c` | p1040 | 9.178 ms | 1.0020 | 1.0019 | 0.30% |
| `sqlite3.c` | mean | | 1.0032 | 1.0007 | |
| `shell.c` | p0 | 3.352 ms | 0.9998 | 0.9994 | 0.90% |
| `shell.c` | p16 | 3.324 ms | 1.0080 | 1.0035 | 0.30% |
| `shell.c` | p32 | 3.336 ms | 1.0048 | 1.0007 | 0.13% |
| `shell.c` | p48 | 3.338 ms | 1.0054 | 1.0024 | 0.63% |
| `shell.c` | p1040 | 3.354 ms | 0.9984 | 0.9967 | 1.09% |
| `shell.c` | mean | | 1.0033 | 1.0005 | |

The 1% gate holds at every placement; the largest ratio is `shell.c` at p16, 1.0080. The means are 0.25% (`sqlite3.c`)
and 0.28% (`shell.c`) above the control's.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 103,432,182 | 103,479,000 (+0.045%) |
| `sqlite3.c` | `branch-misses:u` | 662,845 | 663,109 |
| `shell.c` | `instructions:u` | 35,831,208 | 35,836,286 (+0.014%) |
| `shell.c` | `branch-misses:u` | 216,746 | 216,703 |

Main's and head's objects are identical in every run.

## Correctness tools

- `compare.sh ARM... < cases.txt` compiles each one-line unit with clang, gcc and each arm and compares the object's
  bytes. Rows that hold a string's address differ by layout alone.
- `fuzz.py SEED ARM COUNT [t]` compares 600 random constant expressions with clang; `t` adds operands that are not
  evaluated and have mixed types.
