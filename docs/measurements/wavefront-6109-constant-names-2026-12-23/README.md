# Wavefront: names in integer constant expressions (buster#6109)

Main `1240e703d` (the merge base) against buster#6122's `042fb3826`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.261 ms | 0.9954 | 0.9955 | 1.26% |
| `sqlite3.c` | p16 | 9.198 ms | 0.9996 | 0.9993 | 0.30% |
| `sqlite3.c` | p32 | 9.190 ms | 1.0025 | 1.0006 | 0.19% |
| `sqlite3.c` | p48 | 9.220 ms | 0.9975 | 0.9955 | 0.71% |
| `sqlite3.c` | p1040 | 9.202 ms | 1.0009 | 1.0000 | 0.15% |
| `sqlite3.c` | mean | | 0.9992 | 0.9982 | |
| `shell.c` | p0 | 3.354 ms | 0.9996 | 1.0031 | 0.14% |
| `shell.c` | p16 | 3.345 ms | 1.0055 | 1.0021 | 0.32% |
| `shell.c` | p32 | 3.345 ms | 1.0048 | 1.0021 | 0.33% |
| `shell.c` | p48 | 3.348 ms | 1.0024 | 1.0020 | 0.11% |
| `shell.c` | p1040 | 3.361 ms | 0.9995 | 1.0000 | 1.02% |
| `shell.c` | mean | | 1.0024 | 1.0019 | |

The largest head ratio is `shell.c` at p16, 1.0055. `wf_bench --check-placements` passed for both sets.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,346,609 | 104,359,940 (+0.013%) |
| `sqlite3.c` | `branch-misses:u` | 661,045 | 658,781 |
| `shell.c` | `instructions:u` | 36,106,036 | 36,113,898 (+0.022%) |
| `shell.c` | `branch-misses:u` | 215,639 | 214,267 |

## `buster-wf-opt -O2`

In `opt/`, one hold a unit and placement.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.663 ms | 1.0064 | 1.0042 | 0.25% |
| `sqlite3.c` | p16 | 46.969 ms | 1.0000 | 1.0009 | 0.07% |
| `sqlite3.c` | p32 | 47.058 ms | 0.9988 | 1.0007 | 0.09% |
| `sqlite3.c` | p48 | 46.979 ms | 1.0033 | 0.9976 | 0.97% |
| `sqlite3.c` | p1040 | 46.860 ms | 1.0009 | 0.9987 | 0.83% |
| `sqlite3.c` | mean | | 1.0019 | 1.0004 | |
| `shell.c` | p0 | 15.528 ms | 1.0054 | 0.9998 | 0.49% |
| `shell.c` | p16 | 15.605 ms | 0.9995 | 0.9994 | 0.13% |
| `shell.c` | p32 | 15.627 ms | 0.9985 | 0.9986 | 0.56% |
| `shell.c` | p48 | 15.548 ms | 1.0012 | 1.0008 | 0.24% |
| `shell.c` | p1040 | 15.544 ms | 1.0004 | 0.9983 | 0.45% |
| `shell.c` | mean | | 1.0010 | 0.9994 | |

The largest head ratio is `sqlite3.c` at p0, 1.0064.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,338,541 | 464,412,526 (+0.016%) |
| `sqlite3.c` | `branch-misses:u` | 3,383,995 | 3,397,859 |
| `shell.c` | `instructions:u` | 140,904,856 | 140,936,584 (+0.023%) |
| `shell.c` | `branch-misses:u` | 919,444 | 926,119 |

Main's and head's objects of these two units are identical in every run. `1ee71701e/` has the runs of the change's first commit,
whose largest ratios are 1.0042 and 1.0094 (`sqlite3.c` at p0; it is 1.0064 above).

## Correctness

- `names-in-places.py ARM...` puts 43 expressions with a name in them in 14 places that take an integer constant, in and out
  of a function, and reads the value by clang, gcc and each arm (`names-in-places.txt`: clang/gcc/main/head/head's optimizer).
  Outside the 167 cells whose array may be one of variable length (buster#5560), main reads a wrong value in 149 of 967 and
  accepts 89 that clang and gcc refuse. Head's `buster-wf-cc` reads none wrong and accepts 6, all alignments whose folded
  value is right. The optimizer's two wrong ones have
  `__builtin_constant_p(3)` in an offsetof. It took that builtin as 0 before this change too (buster#6123, not fixed here).
- `fuzz-names.py FIRST LAST ARMS` compares random expressions that have a variable in operands evaluated or not with clang, in
  five places. On 11000 to 13999, head's compilers differ from clang only for `sizeof(char[...])` at file scope, which clang
  refuses for any variable in the bound, evaluated or not (141 of 3,000). Main differs on 1,323.
- The paths in both are the session's scratch directory.
