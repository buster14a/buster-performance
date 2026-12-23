# Wavefront: a `?:` in a case label (buster#6079)

Main `df17369f6` (the merge base) against buster#6102's `eb3241a1f`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.265 ms | 1.0010 | 1.0008 | 0.17% |
| `sqlite3.c` | p16 | 9.239 ms | 0.9990 | 0.9994 | 0.61% |
| `sqlite3.c` | p32 | 9.231 ms | 1.0024 | 1.0103 | 0.44% |
| `sqlite3.c` | p48 | 9.232 ms | 1.0002 | 0.9988 | 0.86% |
| `sqlite3.c` | p1040 | 9.248 ms | 0.9998 | 0.9995 | 0.25% |
| `sqlite3.c` | mean | | 1.0005 | 1.0018 | |
| `shell.c` | p0 | 3.365 ms | 1.0012 | 1.0045 | 0.36% |
| `shell.c` | p16 | 3.355 ms | 0.9995 | 0.9989 | 0.53% |
| `shell.c` | p32 | 3.352 ms | 1.0004 | 0.9983 | 0.20% |
| `shell.c` | p48 | 3.349 ms | 1.0047 | 1.0019 | 0.05% |
| `shell.c` | p1040 | 3.362 ms | 1.0009 | 0.9994 | 0.23% |
| `shell.c` | mean | | 1.0013 | 1.0006 | |

The largest head ratio is `shell.c` at p48, 1.0047. `wf_bench --check-placements` passed for both sets.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,344,962 | 104,353,902 (+0.009%) |
| `sqlite3.c` | `branch-misses:u` | 659,259 | 658,711 |
| `shell.c` | `instructions:u` | 36,099,862 | 36,107,632 (+0.022%) |
| `shell.c` | `branch-misses:u` | 215,757 | 215,124 |

## `buster-wf-opt -O2`

In `opt/`, one hold a unit and placement.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.609 ms | 1.0028 | 1.0006 | 0.07% |
| `sqlite3.c` | p16 | 46.901 ms | 1.0001 | 1.0011 | 0.06% |
| `sqlite3.c` | p32 | 47.029 ms | 1.0008 | 1.0002 | 0.02% |
| `sqlite3.c` | p48 | 46.924 ms | 0.9986 | 0.9999 | 0.25% |
| `sqlite3.c` | p1040 | 46.866 ms | 0.9987 | 1.0011 | 0.37% |
| `sqlite3.c` | mean | | 1.0002 | 1.0006 | |
| `shell.c` | p0 | 15.409 ms | 0.9998 | 1.0005 | 0.20% |
| `shell.c` | p16 | 15.523 ms | 0.9987 | 0.9981 | 0.14% |
| `shell.c` | p32 | 15.514 ms | 0.9995 | 0.9988 | 0.04% |
| `shell.c` | p48 | 15.582 ms | 1.0023 | 1.0011 | 0.12% |
| `shell.c` | p1040 | 15.486 ms | 0.9977 | 1.0000 | 0.96% |
| `shell.c` | mean | | 0.9996 | 0.9997 | |

The largest head ratio is `sqlite3.c` at p0, 1.0028. `--check-placements` has no use here, since `wf_lower_function_body_fast` is
not a symbol of this build; `wf_eval_expr` is at 5 distinct offsets in each set.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,295,820 | 464,267,387 (-0.006%) |
| `sqlite3.c` | `branch-misses:u` | 3,367,824 | 3,374,156 |
| `shell.c` | `instructions:u` | 140,881,519 | 140,877,368 (-0.003%) |
| `shell.c` | `branch-misses:u` | 918,618 | 918,040 |

Main's and head's objects are identical in every run. `164e4a583/` has the `buster-wf-cc` run of the change's first commit,
whose largest ratio is 1.0030.

## Correctness

- `fuzz-case-labels.py FIRST LAST ARMS SHOW` compares 30 random functions a seed with clang: case labels with nested `?:`,
  `c ?: b`, casts, parentheses and ranges, in functions whose labels share the constants' names. On seeds 600 to 699 neither
  of head's compilers has one wrong, nor had `164e4a583`'s on 200 to 349 and 400 to 549. Before the generator had `c ?: b`,
  which main refuses in most places, main's `buster-wf-opt -O2` had 68 of 4,500 wrong on seeds 0 to 149.
- `deep-constants.py` reads integer constants of 1 to 250 nested operators in eleven forms and compares them with clang's:
  `.` right, `X` wrong, `R` refused. Main has wrong values from 33 levels, head none.
- The paths in both are the session's scratch directory.
