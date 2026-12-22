# Wavefront: string initializers (buster#5938, buster#5939)

Main `bd4109cba` (the merge base), buster#5935's head `0d5d3d220` ("#5935") and buster#5944's head `59e56276c` ("head").

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit (40 s and 15 s), pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 (`build.sh`), then stripped. `hashes.txt` has
  their SHA-256. `wf_bench --check-placements` passed for the three sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, #5935, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | #5935 | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.183 ms | 0.9997 | 1.0009 | 1.0008 | 0.19% |
| `sqlite3.c` | p16 | 9.172 ms | 1.0011 | 1.0005 | 1.0004 | 0.34% |
| `sqlite3.c` | p32 | 9.180 ms | 1.0025 | 1.0040 | 1.0037 | 0.43% |
| `sqlite3.c` | p48 | 9.176 ms | 1.0003 | 1.0009 | 1.0020 | 0.28% |
| `sqlite3.c` | p1040 | 9.193 ms | 0.9997 | 1.0019 | 1.0018 | 0.15% |
| `sqlite3.c` | mean | | 1.0007 | 1.0016 | 1.0017 | |
| `shell.c` | p0 | 3.347 ms | 0.9983 | 1.0021 | 0.9991 | 1.41% |
| `shell.c` | p16 | 3.335 ms | 1.0007 | 1.0043 | 1.0018 | 0.24% |
| `shell.c` | p32 | 3.336 ms | 1.0041 | 1.0004 | 1.0041 | 0.26% |
| `shell.c` | p48 | 3.341 ms | 0.9997 | 0.9984 | 1.0022 | 0.15% |
| `shell.c` | p1040 | 3.335 ms | 1.0019 | 1.0005 | 1.0008 | 0.29% |
| `shell.c` | mean | | 1.0009 | 1.0011 | 1.0016 | |

The largest head ratio is `shell.c` at p16, 1.0043. Both means are within 0.05% of the control's.

| Unit | Counter (`perf stat -r 10`, p0) | main | #5935 | head |
| --- | --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,078,560 | 104,088,330 | 104,090,094 (+0.011%) |
| `sqlite3.c` | `branch-misses:u` | 660,095 | 658,659 | 659,894 |
| `shell.c` | `instructions:u` | 36,183,352 | 36,186,575 | 36,187,836 (+0.012%) |
| `shell.c` | `branch-misses:u` | 216,010 | 215,929 | 216,311 |

Main's and head's objects are identical in every run.

## Objects, in the container

`objcmp.sh` compiles SQLite, Lua, c-testsuite, musl and seven RAD Debugger units with each side's `buster-wf-cc`: all
1,627 objects are identical to main's and to #5935's (`objcmp.txt`). Four more RAD files do not compile with any of the
three and are not counted.
