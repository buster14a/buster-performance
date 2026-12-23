# Wavefront: `?:` with an __int128 arm (buster#6181)

Main `e5e2dd1` (the merge base) against `95bbdee` of `claude/wavefront-6181-ternary-common-type`.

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
| `sqlite3.c` | p0 | 9.261 ms | 1.0001 | 0.9987 | 0.25% |
| `sqlite3.c` | p528 | 9.311 ms | 0.9938 | 0.9911 | 3.02% |
| `sqlite3.c` | p1056 | 9.270 ms | 1.0008 | 0.9981 | 0.13% |
| `sqlite3.c` | p1584 | 9.228 ms | 0.9999 | 0.9997 | 0.15% |
| `sqlite3.c` | p2112 | 9.249 ms | 0.9953 | 0.9951 | 2.46% |
| `sqlite3.c` | p2640 | 9.157 ms | 0.9996 | 0.9972 | 0.65% |
| `sqlite3.c` | p3168 | 9.173 ms | 0.9959 | 0.9952 | 0.94% |
| `sqlite3.c` | p3696 | 9.124 ms | 1.0014 | 0.9968 | 0.25% |
| `shell.c` | p0 | 3.366 ms | 1.0018 | 1.0022 | 0.18% |
| `shell.c` | p528 | 3.364 ms | 0.9996 | 0.9998 | 0.28% |
| `shell.c` | p1056 | 3.367 ms | 1.0006 | 1.0002 | 0.41% |
| `shell.c` | p1584 | 3.360 ms | 1.0040 | 1.0045 | 0.45% |
| `shell.c` | p2112 | 3.351 ms | 1.0044 | 1.0041 | 0.16% |
| `shell.c` | p2640 | 3.372 ms | 1.0010 | 1.0032 | 0.60% |
| `shell.c` | p3168 | 3.377 ms | 0.9990 | 0.9995 | 0.30% |
| `shell.c` | p3696 | 3.365 ms | 0.9998 | 1.0014 | 0.17% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,683,222 | 104,683,237 (+0.00%) |
| `sqlite3.c` | `cycles:u` | 46,151,514 | 46,223,013 (+0.15%) |
| `sqlite3.c` | `branch-misses:u` | 659,215 | 659,031 (-0.03%) |
| `shell.c` | `instructions:u` | 36,251,035 | 36,251,042 (+0.00%) |
| `shell.c` | `cycles:u` | 15,898,691 | 15,887,356 (-0.07%) |
| `shell.c` | `branch-misses:u` | 215,819 | 215,159 (-0.31%) |

## `buster-wf-opt -O2`

The same host, holds and placements for the optimizing driver (`opt/`), 15 rounds; its objects of both units are the same too.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 47.192 ms | 0.9962 | 0.9996 | 0.53% |
| `sqlite3.c` | p528 | 46.895 ms | 1.0006 | 0.9978 | 0.72% |
| `sqlite3.c` | p1056 | 47.028 ms | 0.9990 | 0.9971 | 0.58% |
| `sqlite3.c` | p1584 | 47.023 ms | 0.9988 | 0.9998 | 0.26% |
| `sqlite3.c` | p2112 | 46.783 ms | 0.9986 | 1.0003 | 0.34% |
| `sqlite3.c` | p2640 | 46.937 ms | 1.0011 | 0.9996 | 0.46% |
| `sqlite3.c` | p3168 | 46.911 ms | 1.0050 | 0.9986 | 0.27% |
| `sqlite3.c` | p3696 | 46.821 ms | 1.0007 | 0.9996 | 0.44% |
| `shell.c` | p0 | 15.535 ms | 0.9969 | 1.0000 | 0.31% |
| `shell.c` | p528 | 15.482 ms | 1.0029 | 0.9998 | 0.20% |
| `shell.c` | p1056 | 15.472 ms | 1.0032 | 0.9998 | 0.21% |
| `shell.c` | p1584 | 15.491 ms | 0.9970 | 0.9997 | 0.26% |
| `shell.c` | p2112 | 15.489 ms | 0.9965 | 0.9975 | 0.56% |
| `shell.c` | p2640 | 15.468 ms | 1.0014 | 0.9993 | 0.29% |
| `shell.c` | p3168 | 15.466 ms | 1.0028 | 1.0004 | 0.18% |
| `shell.c` | p3696 | 15.458 ms | 1.0014 | 1.0001 | 0.27% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,090,235 | 464,090,254 (+0.00%) |
| `sqlite3.c` | `cycles:u` | 233,403,698 | 231,793,638 (-0.69%) |
| `sqlite3.c` | `branch-misses:u` | 3,403,925 | 3,377,150 (-0.79%) |
| `shell.c` | `instructions:u` | 140,644,150 | 140,644,158 (+0.00%) |
| `shell.c` | `cycles:u` | 67,441,637 | 67,044,191 (-0.59%) |
| `shell.c` | `branch-misses:u` | 923,966 | 918,859 (-0.55%) |
