# Wavefront: arrays of variable length (buster#5560)

Main `2162cfdf3` (the merge base's compiler; the later commits on main are documentation) against the branch: `cabdcba7d` for
`buster-wf-cc`, and `fdfb1df60` for `buster-wf-opt`, whose one change after `cabdcba7d` is in a file that `buster-wf-cc` doesn't
contain.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main. The objects of both units are identical from both compilers.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.200 ms | 1.0016 | 0.9997 | 0.21% |
| `sqlite3.c` | p16 | 9.197 ms | 1.0017 | 0.9988 | 0.38% |
| `sqlite3.c` | p32 | 9.210 ms | 1.0001 | 1.0002 | 0.58% |
| `sqlite3.c` | p48 | 9.190 ms | 0.9995 | 1.0017 | 0.25% |
| `sqlite3.c` | p1040 | 9.211 ms | 1.0007 | 0.9994 | 0.18% |
| `sqlite3.c` | mean | | 1.0007 | 1.0000 | |
| `shell.c` | p0 | 3.345 ms | 1.0056 | 1.0022 | 0.17% |
| `shell.c` | p16 | 3.353 ms | 1.0020 | 1.0019 | 0.32% |
| `shell.c` | p32 | 3.354 ms | 1.0016 | 1.0022 | 0.40% |
| `shell.c` | p48 | 3.343 ms | 1.0062 | 1.0028 | 0.15% |
| `shell.c` | p1040 | 3.357 ms | 1.0012 | 1.0029 | 0.69% |
| `shell.c` | mean | | 1.0033 | 1.0024 | |

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,359,909 | 104,492,539 (+0.13%) |
| `sqlite3.c` | `branch-misses:u` | 658,621 | 658,280 |
| `shell.c` | `instructions:u` | 36,113,876 | 36,159,494 (+0.13%) |
| `shell.c` | `branch-misses:u` | 214,985 | 215,413 |

## `buster-wf-opt -O2`

In `opt/`, one hold a unit and placement.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 47.118 ms | 0.9938 | 0.9991 | 0.24% |
| `sqlite3.c` | p16 | 47.016 ms | 1.0041 | 0.9975 | 1.00% |
| `sqlite3.c` | p32 | 46.901 ms | 1.0064 | 1.0009 | 0.24% |
| `sqlite3.c` | p48 | 46.834 ms | 1.0069 | 0.9991 | 0.39% |
| `sqlite3.c` | p1040 | 46.924 ms | 0.9972 | 0.9987 | 0.57% |
| `sqlite3.c` | mean | | 1.0017 | 0.9991 | |
| `shell.c` | p0 | 15.475 ms | 0.9979 | 1.0014 | 0.12% |
| `shell.c` | p16 | 15.475 ms | 1.0067 | 0.9999 | 0.34% |
| `shell.c` | p32 | 15.485 ms | 1.0080 | 1.0004 | 0.08% |
| `shell.c` | p48 | 15.475 ms | 1.0054 | 1.0017 | 0.09% |
| `shell.c` | p1040 | 15.576 ms | 0.9982 | 1.0055 | 0.13% |
| `shell.c` | mean | | 1.0032 | 1.0018 | |

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,412,577 | 464,487,270 (+0.016%) |
| `shell.c` | `instructions:u` | 140,936,591 | 140,979,541 (+0.030%) |

The first run, at `cabdcba7d`, had means of 1.0053 and 1.0054 and a largest ratio of 1.0084. The checks of an array of variable
length had been inlined into `wf_sink_local_decl`, which grew from 5,975 to 7,012 bytes; out of line it is 5,975 again.

## Programs

- `random-programs.py FIRST LAST ARMS SHOW`: random programs with variably modified types, checked by clang with the address and
  undefined-behaviour sanitizers, then compiled by each arm, checked by `wf_objcheck` and compared.
- `reduce.py FILE.c ARM`: takes lines out of one while its answer stays wrong. It needs MemorySanitizer and
  `-Werror=return-type` beside the other two sanitizers, or it ends in a program without a meaning.
