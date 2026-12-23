# Wavefront: `c ?: b` in floating and address initializers (buster#6101)

Main `8278bc1bd` (the merge base) against buster#6116's `46a86a6b7`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.224 ms | 1.0029 | 1.0022 | 0.27% |
| `sqlite3.c` | p16 | 9.239 ms | 0.9985 | 1.0053 | 1.22% |
| `sqlite3.c` | p32 | 9.227 ms | 0.9991 | 1.0018 | 0.18% |
| `sqlite3.c` | p48 | 9.222 ms | 0.9989 | 0.9981 | 0.49% |
| `sqlite3.c` | p1040 | 9.231 ms | 1.0049 | 1.0026 | 0.14% |
| `sqlite3.c` | mean | | 1.0009 | 1.0020 | |
| `shell.c` | p0 | 3.347 ms | 1.0058 | 1.0017 | 0.49% |
| `shell.c` | p16 | 3.358 ms | 0.9967 | 0.9973 | 0.33% |
| `shell.c` | p32 | 3.351 ms | 0.9988 | 1.0014 | 0.25% |
| `shell.c` | p48 | 3.350 ms | 0.9991 | 0.9989 | 0.54% |
| `shell.c` | p1040 | 3.360 ms | 0.9994 | 1.0001 | 0.34% |
| `shell.c` | mean | | 1.0000 | 0.9999 | |

The largest head ratio is `shell.c` at p0, 1.0058. `wf_bench --check-placements` passed for both sets.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,343,151 | 104,346,558 (+0.003%) |
| `sqlite3.c` | `branch-misses:u` | 656,698 | 660,587 |
| `shell.c` | `instructions:u` | 36,105,726 | 36,105,996 (+0.001%) |
| `shell.c` | `branch-misses:u` | 213,546 | 215,902 |

## `buster-wf-opt -O2`

In `opt/`, one hold a unit and placement. `wf_eval_expr` is at 5 distinct offsets in each set.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.945 ms | 0.9964 | 0.9989 | 0.22% |
| `sqlite3.c` | p16 | 46.661 ms | 1.0056 | 1.0012 | 0.41% |
| `sqlite3.c` | p32 | 46.732 ms | 1.0050 | 0.9998 | 0.43% |
| `sqlite3.c` | p48 | 47.012 ms | 0.9995 | 0.9983 | 0.83% |
| `sqlite3.c` | p1040 | 46.930 ms | 1.0005 | 0.9983 | 1.20% |
| `sqlite3.c` | mean | | 1.0014 | 0.9993 | |
| `shell.c` | p0 | 15.429 ms | 0.9982 | 1.0007 | 0.17% |
| `shell.c` | p16 | 15.405 ms | 1.0057 | 0.9989 | 0.05% |
| `shell.c` | p32 | 15.414 ms | 1.0053 | 1.0020 | 0.13% |
| `shell.c` | p48 | 15.463 ms | 0.9986 | 1.0004 | 0.22% |
| `shell.c` | p1040 | 15.427 ms | 1.0001 | 0.9988 | 0.65% |
| `shell.c` | mean | | 1.0016 | 1.0002 | |

The largest head ratio is `shell.c` at p16, 1.0057.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,332,396 | 464,338,550 (+0.001%) |
| `sqlite3.c` | `branch-misses:u` | 3,403,703 | 3,386,623 |
| `shell.c` | `instructions:u` | 140,904,202 | 140,904,864 (+0.000%) |
| `shell.c` | `branch-misses:u` | 921,904 | 918,290 |

Main's and head's objects are identical in every run. `f74e2e8a1/` has the `buster-wf-cc` run of the change's first commit,
whose largest ratio is 1.0045.

## Correctness

- `fuzz-initializers.py FIRST LAST ARMS SHOW` compares 40 random static objects a seed with clang: floating and pointer
  initializers with nested `c ?: b` and `c ? a : b`. On seeds 400 to 499 neither of head's compilers has one wrong. On
  seeds 0 to 399 of earlier builds, the only ones to differ (277, 305 and 366) convert a value above `INT_MAX` to `int`, which is
  undefined; main differs from clang on such a conversion without `?:` too.
- `initializer-places.py ARM...` puts 87 expressions in eight places each. Main refuses 585 of the 696 and has 14 wrong, 7 of
  them null function pointers. Head refuses 13 (buster#6111, buster#6112) and has 3 wrong (buster#6110), all older faults.
- `deep-initializers.py` nests 1 to 200 operators in ten forms: `.` right, `X` wrong, `R` refused. Main has null pointers from
  33, and refuses a flat floating chain of `? :` from 16. Head has no wrong one, and reads at least 64 in every form.
- The paths in all three are the session's scratch directory.
