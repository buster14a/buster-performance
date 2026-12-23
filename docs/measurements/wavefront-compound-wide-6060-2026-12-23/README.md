# Wavefront: a compound assignment by a wider operand (buster#6060)

Main `e5e2dd1` (the merge base) against `01f8db6` of `claude/wavefront-6060-compound-common-type`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, four holds, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), stripped;
  `hashes.txt` has their SHA-256. Each arm's eight placements are distinct (`wf_bench --check-placements`), but the change
  moves `wf_handle_directive` and `wf_warp_inactive_if` between the arms, so the check reports a mismatch there: read the
  ratios over the sweep, not one pad's.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).
- **Objects:** `sqlite3.c`'s and `shell.c`'s are byte-identical from both compilers.

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.276 ms | 1.0074 | 1.0025 | 0.23% |
| `sqlite3.c` | p528 | 9.252 ms | 1.0006 | 0.9992 | 0.38% |
| `sqlite3.c` | p1056 | 9.290 ms | 0.9994 | 0.9979 | 0.60% |
| `sqlite3.c` | p1584 | 9.242 ms | 1.0010 | 0.9998 | 0.06% |
| `sqlite3.c` | p2112 | 9.230 ms | 1.0027 | 1.0061 | 0.26% |
| `sqlite3.c` | p2640 | 9.262 ms | 0.9996 | 0.9987 | 0.23% |
| `sqlite3.c` | p3168 | 9.316 ms | 0.9924 | 0.9973 | 2.40% |
| `sqlite3.c` | p3696 | 9.228 ms | 1.0002 | 0.9994 | 0.21% |
| `shell.c` | p0 | 3.365 ms | 1.0024 | 1.0030 | 0.33% |
| `shell.c` | p528 | 3.368 ms | 0.9975 | 1.0025 | 0.60% |
| `shell.c` | p1056 | 3.362 ms | 1.0028 | 1.0009 | 0.18% |
| `shell.c` | p1584 | 3.371 ms | 0.9999 | 0.9975 | 0.98% |
| `shell.c` | p2112 | 3.353 ms | 1.0033 | 1.0010 | 0.17% |
| `shell.c` | p2640 | 3.366 ms | 1.0008 | 1.0038 | 0.31% |
| `shell.c` | p3168 | 3.373 ms | 1.0037 | 1.0040 | 0.17% |
| `shell.c` | p3696 | 3.370 ms | 0.9990 | 1.0020 | 0.31% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,683,202 | 104,689,378 (+0.01%) |
| `sqlite3.c` | `cycles:u` | 46,147,757 | 46,426,248 (+0.60%) |
| `sqlite3.c` | `branch-misses:u` | 659,567 | 659,745 (+0.03%) |
| `shell.c` | `instructions:u` | 36,251,015 | 36,252,469 (+0.00%) |
| `shell.c` | `cycles:u` | 15,867,100 | 15,981,724 (+0.72%) |
| `shell.c` | `branch-misses:u` | 215,577 | 215,372 (-0.10%) |

## `buster-wf-opt -O2`

The same host, holds and placements for the optimizing driver (`opt/`), 15 rounds; its objects of both units are the same too.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 47.432 ms | 0.9955 | 0.9997 | 0.94% |
| `sqlite3.c` | p528 | 46.867 ms | 0.9996 | 1.0016 | 0.17% |
| `sqlite3.c` | p1056 | 46.898 ms | 0.9990 | 1.0012 | 0.21% |
| `sqlite3.c` | p1584 | 46.981 ms | 1.0004 | 0.9997 | 0.74% |
| `sqlite3.c` | p2112 | 46.848 ms | 1.0033 | 1.0000 | 0.19% |
| `sqlite3.c` | p2640 | 46.981 ms | 0.9985 | 0.9993 | 0.35% |
| `sqlite3.c` | p3168 | 46.873 ms | 1.0010 | 0.9998 | 0.35% |
| `sqlite3.c` | p3696 | 46.904 ms | 0.9997 | 0.9993 | 0.44% |
| `shell.c` | p0 | 15.548 ms | 0.9978 | 1.0016 | 0.32% |
| `shell.c` | p528 | 15.471 ms | 0.9976 | 1.0003 | 0.23% |
| `shell.c` | p1056 | 15.488 ms | 0.9971 | 0.9997 | 0.24% |
| `shell.c` | p1584 | 15.501 ms | 0.9985 | 0.9982 | 0.53% |
| `shell.c` | p2112 | 15.449 ms | 1.0007 | 1.0007 | 0.19% |
| `shell.c` | p2640 | 15.468 ms | 1.0009 | 1.0005 | 0.09% |
| `shell.c` | p3168 | 15.479 ms | 1.0000 | 0.9983 | 0.47% |
| `shell.c` | p3696 | 15.453 ms | 1.0013 | 0.9999 | 0.20% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,090,235 | 464,104,603 (+0.00%) |
| `sqlite3.c` | `cycles:u` | 233,122,627 | 232,817,247 (-0.13%) |
| `sqlite3.c` | `branch-misses:u` | 3,403,125 | 3,422,368 (+0.57%) |
| `shell.c` | `instructions:u` | 140,644,133 | 140,647,110 (+0.00%) |
| `shell.c` | `cycles:u` | 67,390,276 | 67,230,810 (-0.24%) |
| `shell.c` | `branch-misses:u` | 922,761 | 926,304 (+0.38%) |
