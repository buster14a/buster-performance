# Static `__int128` initializers (buster#6011)

Main `1889e56db` (the merge base) against `9fa9a9a71` of `claude/wavefront-6011-static-int128`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, four holds for each driver, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), stripped;
  `hashes.txt` has their SHA-256. Each arm's eight placements are distinct (`wf_bench --check-placements`).
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).
- **Objects:** `sqlite3.c`'s and `shell.c`'s are byte-identical from both compilers, with either driver.

Means of the copies' after-itself medians; ratios are to main.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.330 ms | 1.0007 | 0.9975 | 1.42% |
| `sqlite3.c` | p528 | 9.338 ms | 0.9955 | 0.9964 | 2.23% |
| `sqlite3.c` | p1056 | 9.418 ms | 1.0019 | 1.0015 | 0.22% |
| `sqlite3.c` | p1584 | 9.299 ms | 0.9997 | 1.0005 | 0.25% |
| `sqlite3.c` | p2112 | 9.313 ms | 0.9962 | 0.9930 | 2.70% |
| `sqlite3.c` | p2640 | 9.293 ms | 1.0006 | 1.0030 | 0.47% |
| `sqlite3.c` | p3168 | 9.313 ms | 1.0024 | 0.9968 | 1.14% |
| `sqlite3.c` | p3696 | 9.258 ms | 1.0055 | 0.9996 | 0.23% |
| `shell.c` | p0 | 3.369 ms | 1.0044 | 1.0032 | 0.22% |
| `shell.c` | p528 | 3.373 ms | 1.0025 | 1.0034 | 0.32% |
| `shell.c` | p1056 | 3.378 ms | 1.0042 | 1.0029 | 0.16% |
| `shell.c` | p1584 | 3.375 ms | 1.0026 | 1.0017 | 0.13% |
| `shell.c` | p2112 | 3.393 ms | 0.9963 | 0.9976 | 1.69% |
| `shell.c` | p2640 | 3.389 ms | 0.9978 | 1.0022 | 0.37% |
| `shell.c` | p3168 | 3.378 ms | 1.0026 | 1.0009 | 0.91% |
| `shell.c` | p3696 | 3.376 ms | 1.0034 | 1.0030 | 0.74% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 105,050,011 | 105,116,447 (+0.06%) |
| `sqlite3.c` | `cycles:u` | 46,443,788 | 46,463,629 (+0.04%) |
| `sqlite3.c` | `branch-misses:u` | 658,658 | 656,557 (-0.32%) |
| `shell.c` | `instructions:u` | 36,346,614 | 36,347,780 (+0.00%) |
| `shell.c` | `cycles:u` | 15,947,551 | 15,940,719 (-0.04%) |
| `shell.c` | `branch-misses:u` | 215,003 | 215,058 (+0.03%) |

## `buster-wf-opt -O2`

15 rounds; its files are in `opt/`.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 47.281 ms | 0.9915 | 0.9977 | 0.52% |
| `sqlite3.c` | p528 | 46.968 ms | 0.9970 | 1.0008 | 0.24% |
| `sqlite3.c` | p1056 | 46.892 ms | 1.0000 | 1.0001 | 0.52% |
| `sqlite3.c` | p1584 | 46.889 ms | 1.0035 | 1.0002 | 0.20% |
| `sqlite3.c` | p2112 | 46.885 ms | 1.0011 | 1.0011 | 0.33% |
| `sqlite3.c` | p2640 | 47.022 ms | 0.9992 | 0.9975 | 0.51% |
| `sqlite3.c` | p3168 | 46.944 ms | 1.0025 | 0.9987 | 0.52% |
| `sqlite3.c` | p3696 | 46.971 ms | 0.9974 | 0.9989 | 0.62% |
| `shell.c` | p0 | 15.557 ms | 0.9930 | 1.0001 | 0.41% |
| `shell.c` | p528 | 15.518 ms | 0.9965 | 0.9992 | 0.37% |
| `shell.c` | p1056 | 15.503 ms | 0.9971 | 0.9983 | 0.75% |
| `shell.c` | p1584 | 15.481 ms | 0.9996 | 1.0004 | 0.38% |
| `shell.c` | p2112 | 15.478 ms | 0.9981 | 0.9999 | 0.23% |
| `shell.c` | p2640 | 15.481 ms | 1.0043 | 1.0007 | 0.31% |
| `shell.c` | p3168 | 15.460 ms | 1.0002 | 0.9996 | 0.17% |
| `shell.c` | p3696 | 15.508 ms | 0.9971 | 0.9993 | 0.58% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,483,352 | 464,620,637 (+0.03%) |
| `sqlite3.c` | `cycles:u` | 233,523,051 | 231,663,023 (-0.80%) |
| `sqlite3.c` | `branch-misses:u` | 3,413,636 | 3,373,750 (-1.17%) |
| `shell.c` | `instructions:u` | 140,750,022 | 140,749,935 (-0.00%) |
| `shell.c` | `cycles:u` | 67,433,415 | 66,918,662 (-0.76%) |
| `shell.c` | `branch-misses:u` | 926,576 | 917,962 (-0.93%) |
