# Wavefront: the initializer walk's designators, ranges and unions (buster#6113 and others)

Main `a8c8ac0181` against buster#6233's `c116965e09`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Gate:** `gate.sh` (25 repetitions) and, for `raddbg_main.c`, `gate-rad.sh` (11): `wf_bench --pair --copies 4`, arms
  main, head and main-again (the A/A control). Means of the copies' after-itself medians; ratios are to main. The
  objects of all three units are identical.
- **Result:** every ratio is under 1.01. `raddbg_main.c`, with the most designated tables, is about 0.6% slower at the
  mean, above its control, with 0.46% more instructions.

**`buster-wf-cc`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.322 ms | 1.0020 | 1.0006 | 0.25% |
| `sqlite3.c` | p16 | 9.267 ms | 1.0077 | 1.0025 | 0.10% |
| `sqlite3.c` | p32 | 9.301 ms | 1.0031 | 1.0028 | 0.12% |
| `sqlite3.c` | p48 | 9.282 ms | 1.0019 | 1.0010 | 0.25% |
| `sqlite3.c` | p1040 | 9.274 ms | 1.0036 | 1.0003 | 0.16% |
| `sqlite3.c` | mean | | 1.0037 | 1.0014 | |
| `shell.c` | p0 | 3.379 ms | 1.0041 | 1.0023 | 0.55% |
| `shell.c` | p16 | 3.379 ms | 1.0001 | 0.9985 | 1.73% |
| `shell.c` | p32 | 3.377 ms | 1.0034 | 1.0042 | 0.47% |
| `shell.c` | p48 | 3.384 ms | 1.0028 | 1.0021 | 0.40% |
| `shell.c` | p1040 | 3.372 ms | 1.0034 | 0.9992 | 1.12% |
| `shell.c` | mean | | 1.0028 | 1.0013 | |
| `raddbg_main.c` | p0 | 35.117 ms | 1.0040 | 0.9990 | 0.26% |
| `raddbg_main.c` | p16 | 35.084 ms | 1.0075 | 0.9994 | 0.17% |
| `raddbg_main.c` | p32 | 35.061 ms | 1.0078 | 0.9995 | 0.23% |
| `raddbg_main.c` | p48 | 35.121 ms | 1.0051 | 0.9979 | 0.95% |
| `raddbg_main.c` | p1040 | 35.032 ms | 1.0062 | 0.9980 | 0.79% |
| `raddbg_main.c` | mean | | 1.0061 | 0.9988 | |

- `sqlite3.c`: `instructions:u` 105,567,337 to 105,683,076 (+0.110%), largest ratio 1.0077
- `shell.c`: `instructions:u` 36,455,054 to 36,469,963 (+0.041%), largest ratio 1.0041
- `raddbg_main.c`: `instructions:u` 481,747,821 to 483,962,020 (+0.460%), largest ratio 1.0078

**`buster-wf-opt -O2`**

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.799 ms | 1.0003 | 1.0012 | 0.04% |
| `sqlite3.c` | p16 | 47.127 ms | 1.0010 | 0.9982 | 0.90% |
| `sqlite3.c` | p32 | 47.019 ms | 1.0033 | 0.9996 | 0.53% |
| `sqlite3.c` | p48 | 46.770 ms | 1.0030 | 1.0034 | 0.32% |
| `sqlite3.c` | p1040 | 46.966 ms | 1.0020 | 1.0008 | 0.19% |
| `sqlite3.c` | mean | | 1.0019 | 1.0006 | |
| `shell.c` | p0 | 15.440 ms | 1.0010 | 1.0029 | 0.22% |
| `shell.c` | p16 | 15.527 ms | 1.0019 | 1.0009 | 0.26% |
| `shell.c` | p32 | 15.460 ms | 1.0054 | 1.0010 | 0.09% |
| `shell.c` | p48 | 15.455 ms | 1.0016 | 1.0005 | 0.30% |
| `shell.c` | p1040 | 15.512 ms | 0.9972 | 0.9995 | 0.81% |
| `shell.c` | mean | | 1.0014 | 1.0010 | |

- `sqlite3.c`: `instructions:u` 465,042,687 to 465,200,413 (+0.034%), largest ratio 1.0033
- `shell.c`: `instructions:u` 140,845,686 to 140,861,219 (+0.011%), largest ratio 1.0054
