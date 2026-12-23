# Wavefront: refuse a named `__int128` bit-field (buster#6221)

Main `8a00f3f77` (the merge base) against `91cf4f5da` of `claude/wavefront-6221-int128-bitfield`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, four holds for each driver, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), stripped;
  `hashes.txt` has their SHA-256. Each arm's eight placements are distinct (`wf_bench --check-placements`).
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).
- **Objects:** `sqlite3.c`'s and `shell.c`'s are byte-identical from both compilers, with either driver.

Means of the copies' after-itself medians; ratios are to main.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.344 ms | 1.0006 | 0.9979 | 1.23% |
| `sqlite3.c` | p528 | 9.327 ms | 0.9967 | 0.9965 | 0.93% |
| `sqlite3.c` | p1056 | 9.307 ms | 1.0010 | 1.0004 | 0.09% |
| `sqlite3.c` | p1584 | 9.308 ms | 0.9982 | 1.0008 | 0.90% |
| `sqlite3.c` | p2112 | 9.286 ms | 0.9996 | 0.9994 | 0.29% |
| `sqlite3.c` | p2640 | 9.282 ms | 0.9990 | 1.0000 | 0.11% |
| `sqlite3.c` | p3168 | 9.364 ms | 0.9953 | 0.9945 | 2.11% |
| `sqlite3.c` | p3696 | 9.303 ms | 0.9994 | 1.0002 | 0.17% |
| `shell.c` | p0 | 3.376 ms | 1.0063 | 1.0040 | 0.28% |
| `shell.c` | p528 | 3.371 ms | 1.0024 | 1.0010 | 0.11% |
| `shell.c` | p1056 | 3.374 ms | 1.0054 | 0.9995 | 0.49% |
| `shell.c` | p1584 | 3.373 ms | 1.0009 | 1.0002 | 0.18% |
| `shell.c` | p2112 | 3.371 ms | 1.0020 | 1.0004 | 0.12% |
| `shell.c` | p2640 | 3.369 ms | 1.0023 | 0.9998 | 0.34% |
| `shell.c` | p3168 | 3.372 ms | 0.9991 | 1.0030 | 0.27% |
| `shell.c` | p3696 | 3.396 ms | 0.9944 | 0.9948 | 2.89% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 105,568,314 | 105,568,693 (+0.00%) |
| `sqlite3.c` | `cycles:u` | 46,347,387 | 46,512,599 (+0.36%) |
| `sqlite3.c` | `branch-misses:u` | 656,233 | 658,102 (+0.28%) |
| `shell.c` | `instructions:u` | 36,455,404 | 36,455,351 (-0.00%) |
| `shell.c` | `cycles:u` | 15,974,143 | 15,943,650 (-0.19%) |
| `shell.c` | `branch-misses:u` | 215,530 | 215,167 (-0.17%) |

## `buster-wf-opt -O2`

15 rounds; its files are in `opt/`.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 47.012 ms | 0.9966 | 0.9988 | 0.68% |
| `sqlite3.c` | p528 | 47.466 ms | 1.0021 | 0.9996 | 0.53% |
| `sqlite3.c` | p1056 | 46.969 ms | 1.0035 | 1.0040 | 0.11% |
| `sqlite3.c` | p1584 | 46.966 ms | 1.0019 | 0.9991 | 0.26% |
| `sqlite3.c` | p2112 | 46.973 ms | 0.9977 | 1.0012 | 0.10% |
| `sqlite3.c` | p2640 | 47.258 ms | 0.9975 | 0.9975 | 0.36% |
| `sqlite3.c` | p3168 | 46.996 ms | 1.0027 | 0.9996 | 0.15% |
| `sqlite3.c` | p3696 | 47.029 ms | 0.9967 | 0.9997 | 0.39% |
| `shell.c` | p0 | 15.541 ms | 0.9958 | 0.9988 | 0.20% |
| `shell.c` | p528 | 15.543 ms | 1.0036 | 1.0009 | 0.14% |
| `shell.c` | p1056 | 15.516 ms | 0.9992 | 0.9995 | 0.24% |
| `shell.c` | p1584 | 15.484 ms | 1.0001 | 1.0004 | 0.14% |
| `shell.c` | p2112 | 15.572 ms | 0.9998 | 0.9964 | 0.27% |
| `shell.c` | p2640 | 15.598 ms | 0.9981 | 0.9983 | 0.76% |
| `shell.c` | p3168 | 15.516 ms | 0.9982 | 0.9988 | 0.14% |
| `shell.c` | p3696 | 15.525 ms | 0.9976 | 0.9992 | 0.08% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 465,043,137 | 465,044,807 (+0.00%) |
| `sqlite3.c` | `cycles:u` | 234,176,075 | 231,693,507 (-1.06%) |
| `sqlite3.c` | `branch-misses:u` | 3,362,656 | 3,359,854 (-0.08%) |
| `shell.c` | `instructions:u` | 140,845,973 | 140,846,874 (+0.00%) |
| `shell.c` | `cycles:u` | 67,950,960 | 67,313,257 (-0.94%) |
| `shell.c` | `branch-misses:u` | 918,427 | 914,269 (-0.45%) |
