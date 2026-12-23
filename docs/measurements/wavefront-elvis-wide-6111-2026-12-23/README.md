# GNU `a ?: b` with a wide or complex `a` (buster#6111)

Main `1889e56db` (the merge base) against `69fd389` of `claude/wavefront-6111-elvis-wide`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, four holds for each driver, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), stripped;
  `hashes.txt` has their SHA-256. Each arm's eight placements are distinct (`wf_bench --check-placements`).
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).
- **Objects:** `sqlite3.c`'s and `shell.c`'s are byte-identical from both compilers, with either driver.

Means of the copies' after-itself medians; ratios are to main.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.306 ms | 0.9972 | 0.9996 | 0.39% |
| `sqlite3.c` | p528 | 9.281 ms | 1.0035 | 1.0007 | 0.17% |
| `sqlite3.c` | p1056 | 9.301 ms | 1.0015 | 1.0003 | 0.07% |
| `sqlite3.c` | p1584 | 9.285 ms | 0.9975 | 1.0010 | 0.19% |
| `sqlite3.c` | p2112 | 9.250 ms | 1.0001 | 0.9999 | 0.28% |
| `sqlite3.c` | p2640 | 9.293 ms | 0.9979 | 0.9994 | 0.72% |
| `sqlite3.c` | p3168 | 9.270 ms | 1.0053 | 1.0010 | 0.04% |
| `sqlite3.c` | p3696 | 9.285 ms | 0.9962 | 0.9967 | 1.27% |
| `shell.c` | p0 | 3.376 ms | 0.9995 | 1.0003 | 0.53% |
| `shell.c` | p528 | 3.367 ms | 1.0037 | 1.0052 | 0.29% |
| `shell.c` | p1056 | 3.377 ms | 1.0013 | 1.0000 | 0.29% |
| `shell.c` | p1584 | 3.377 ms | 0.9996 | 1.0010 | 0.31% |
| `shell.c` | p2112 | 3.360 ms | 1.0025 | 1.0003 | 0.32% |
| `shell.c` | p2640 | 3.369 ms | 1.0021 | 1.0028 | 0.10% |
| `shell.c` | p3168 | 3.368 ms | 1.0006 | 1.0003 | 0.38% |
| `shell.c` | p3696 | 3.366 ms | 1.0001 | 0.9985 | 0.61% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 105,050,012 | 105,050,043 (+0.00%) |
| `sqlite3.c` | `cycles:u` | 46,315,927 | 46,161,719 (-0.33%) |
| `sqlite3.c` | `branch-misses:u` | 658,285 | 656,831 (-0.22%) |
| `shell.c` | `instructions:u` | 36,346,613 | 36,346,645 (+0.00%) |
| `shell.c` | `cycles:u` | 15,904,471 | 15,887,801 (-0.10%) |
| `shell.c` | `branch-misses:u` | 215,528 | 214,911 (-0.29%) |

## `buster-wf-opt -O2`

15 rounds; its files are in `opt/`.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 47.247 ms | 0.9987 | 0.9999 | 0.50% |
| `sqlite3.c` | p528 | 47.017 ms | 1.0004 | 1.0003 | 0.22% |
| `sqlite3.c` | p1056 | 46.895 ms | 1.0006 | 1.0013 | 0.05% |
| `sqlite3.c` | p1584 | 47.037 ms | 0.9959 | 0.9970 | 0.62% |
| `sqlite3.c` | p2112 | 47.000 ms | 0.9982 | 1.0004 | 0.57% |
| `sqlite3.c` | p2640 | 46.894 ms | 0.9988 | 1.0007 | 0.25% |
| `sqlite3.c` | p3168 | 47.000 ms | 0.9996 | 1.0011 | 0.41% |
| `sqlite3.c` | p3696 | 46.935 ms | 1.0007 | 1.0006 | 0.23% |
| `shell.c` | p0 | 15.585 ms | 0.9945 | 0.9974 | 0.15% |
| `shell.c` | p528 | 15.500 ms | 1.0011 | 1.0007 | 0.38% |
| `shell.c` | p1056 | 15.468 ms | 0.9991 | 0.9996 | 0.26% |
| `shell.c` | p1584 | 15.481 ms | 0.9996 | 1.0011 | 0.37% |
| `shell.c` | p2112 | 15.493 ms | 0.9999 | 1.0004 | 0.24% |
| `shell.c` | p2640 | 15.542 ms | 0.9989 | 0.9968 | 0.92% |
| `shell.c` | p3168 | 15.456 ms | 1.0011 | 0.9999 | 0.18% |
| `shell.c` | p3696 | 15.510 ms | 0.9970 | 0.9988 | 0.73% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,483,351 | 464,483,192 (-0.00%) |
| `sqlite3.c` | `cycles:u` | 233,845,164 | 232,292,419 (-0.66%) |
| `sqlite3.c` | `branch-misses:u` | 3,412,810 | 3,400,775 (-0.35%) |
| `shell.c` | `instructions:u` | 140,750,022 | 140,749,922 (-0.00%) |
| `shell.c` | `cycles:u` | 67,669,473 | 67,290,071 (-0.56%) |
| `shell.c` | `branch-misses:u` | 927,122 | 923,166 (-0.43%) |

## Combined with main

The same experiments after main was merged into the branch: main `010fbb96b` against `93890e2d8` (`combined/`). `buster-wf-cc`:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.294 ms | 0.9994 | 1.0000 | 0.25% |
| `sqlite3.c` | p528 | 9.278 ms | 1.0005 | 1.0006 | 0.20% |
| `sqlite3.c` | p1056 | 9.291 ms | 1.0013 | 1.0000 | 0.28% |
| `sqlite3.c` | p1584 | 9.257 ms | 0.9996 | 1.0004 | 0.09% |
| `sqlite3.c` | p2112 | 9.264 ms | 0.9995 | 1.0011 | 0.33% |
| `sqlite3.c` | p2640 | 9.302 ms | 1.0007 | 0.9999 | 0.36% |
| `sqlite3.c` | p3168 | 9.295 ms | 1.0012 | 0.9990 | 0.47% |
| `sqlite3.c` | p3696 | 9.358 ms | 1.0005 | 0.9989 | 0.75% |
| `shell.c` | p0 | 3.379 ms | 0.9984 | 1.0018 | 0.41% |
| `shell.c` | p528 | 3.368 ms | 1.0014 | 1.0012 | 0.23% |
| `shell.c` | p1056 | 3.378 ms | 1.0015 | 1.0022 | 0.04% |
| `shell.c` | p1584 | 3.380 ms | 0.9991 | 0.9998 | 0.69% |
| `shell.c` | p2112 | 3.368 ms | 0.9972 | 0.9994 | 0.47% |
| `shell.c` | p2640 | 3.370 ms | 1.0057 | 1.0031 | 0.17% |
| `shell.c` | p3168 | 3.382 ms | 1.0009 | 1.0013 | 0.21% |
| `shell.c` | p3696 | 3.373 ms | 1.0033 | 1.0020 | 0.27% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 105,169,088 | 105,169,119 (+0.00%) |
| `sqlite3.c` | `cycles:u` | 46,296,819 | 46,218,714 (-0.17%) |
| `sqlite3.c` | `branch-misses:u` | 656,749 | 655,962 (-0.12%) |
| `shell.c` | `instructions:u` | 36,356,020 | 36,356,051 (+0.00%) |
| `shell.c` | `cycles:u` | 15,939,397 | 15,836,130 (-0.65%) |
| `shell.c` | `branch-misses:u` | 215,757 | 213,877 (-0.87%) |

`buster-wf-opt -O2` (`combined/opt/`):

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.994 ms | 0.9985 | 1.0015 | 0.72% |
| `sqlite3.c` | p528 | 46.860 ms | 0.9987 | 0.9999 | 0.56% |
| `sqlite3.c` | p1056 | 46.812 ms | 0.9981 | 1.0013 | 0.20% |
| `sqlite3.c` | p1584 | 46.893 ms | 0.9995 | 0.9992 | 0.67% |
| `sqlite3.c` | p2112 | 47.033 ms | 0.9958 | 0.9977 | 1.00% |
| `sqlite3.c` | p2640 | 46.811 ms | 0.9991 | 1.0011 | 0.69% |
| `sqlite3.c` | p3168 | 46.731 ms | 1.0014 | 1.0013 | 0.20% |
| `sqlite3.c` | p3696 | 46.822 ms | 1.0020 | 1.0018 | 0.11% |
| `shell.c` | p0 | 15.496 ms | 0.9988 | 1.0028 | 0.22% |
| `shell.c` | p528 | 15.470 ms | 0.9971 | 0.9999 | 0.73% |
| `shell.c` | p1056 | 15.482 ms | 0.9976 | 1.0001 | 0.55% |
| `shell.c` | p1584 | 15.471 ms | 1.0006 | 1.0010 | 0.22% |
| `shell.c` | p2112 | 15.480 ms | 0.9990 | 1.0013 | 0.26% |
| `shell.c` | p2640 | 15.489 ms | 0.9991 | 1.0002 | 0.34% |
| `shell.c` | p3168 | 15.440 ms | 1.0025 | 1.0006 | 0.16% |
| `shell.c` | p3696 | 15.524 ms | 0.9988 | 0.9986 | 0.47% |

| Unit | Counter (`perf stat -r 10`) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,648,272 | 464,648,112 (-0.00%) |
| `sqlite3.c` | `cycles:u` | 233,536,814 | 231,984,851 (-0.66%) |
| `sqlite3.c` | `branch-misses:u` | 3,383,018 | 3,375,051 (-0.24%) |
| `shell.c` | `instructions:u` | 140,749,046 | 140,748,947 (-0.00%) |
| `shell.c` | `cycles:u` | 67,425,552 | 66,952,431 (-0.70%) |
| `shell.c` | `branch-misses:u` | 921,161 | 917,367 (-0.41%) |
