# Wavefront: names in integer constant expressions (buster#6109)

Main `1240e703d` (the merge base) against `1ee71701e`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.229 ms | 1.0014 | 1.0001 | 0.18% |
| `sqlite3.c` | p16 | 9.203 ms | 0.9995 | 0.9989 | 0.17% |
| `sqlite3.c` | p32 | 9.200 ms | 1.0031 | 0.9999 | 0.09% |
| `sqlite3.c` | p48 | 9.196 ms | 1.0030 | 1.0000 | 0.26% |
| `sqlite3.c` | p1040 | 9.235 ms | 0.9995 | 0.9979 | 0.81% |
| `sqlite3.c` | mean | | 1.0013 | 0.9994 | |
| `shell.c` | p0 | 3.360 ms | 1.0010 | 1.0018 | 0.30% |
| `shell.c` | p16 | 3.345 ms | 1.0040 | 1.0019 | 0.24% |
| `shell.c` | p32 | 3.344 ms | 1.0042 | 1.0067 | 0.11% |
| `shell.c` | p48 | 3.351 ms | 1.0017 | 0.9996 | 0.51% |
| `shell.c` | p1040 | 3.352 ms | 1.0030 | 1.0016 | 0.25% |
| `shell.c` | mean | | 1.0028 | 1.0023 | |

The largest head ratio is `shell.c` at p32, 1.0042. `wf_bench --check-placements` passed for both sets.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,346,609 | 104,358,720 (+0.012%) |
| `sqlite3.c` | `branch-misses:u` | 661,282 | 660,577 |
| `shell.c` | `instructions:u` | 36,106,022 | 36,113,127 (+0.020%) |
| `shell.c` | `branch-misses:u` | 215,535 | 214,892 |

## `buster-wf-opt -O2`

In `opt/`, one hold a unit and placement.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.525 ms | 1.0094 | 1.0011 | 0.26% |
| `sqlite3.c` | p16 | 46.743 ms | 0.9986 | 1.0006 | 0.31% |
| `sqlite3.c` | p32 | 46.978 ms | 0.9975 | 0.9986 | 0.28% |
| `sqlite3.c` | p48 | 46.795 ms | 1.0021 | 0.9999 | 0.29% |
| `sqlite3.c` | p1040 | 46.676 ms | 1.0009 | 0.9999 | 0.35% |
| `sqlite3.c` | mean | | 1.0017 | 1.0000 | |
| `shell.c` | p0 | 15.543 ms | 1.0031 | 0.9952 | 1.98% |
| `shell.c` | p16 | 15.454 ms | 0.9980 | 0.9989 | 0.10% |
| `shell.c` | p32 | 15.479 ms | 0.9968 | 0.9990 | 0.31% |
| `shell.c` | p48 | 15.411 ms | 0.9998 | 0.9999 | 0.12% |
| `shell.c` | p1040 | 15.487 ms | 0.9989 | 1.0007 | 0.25% |
| `shell.c` | mean | | 0.9993 | 0.9987 | |

The largest head ratio is `sqlite3.c` at p0, 1.0094; the other nine are at most 1.0031.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,338,541 | 464,391,295 (+0.011%) |
| `sqlite3.c` | `branch-misses:u` | 3,384,511 | 3,396,343 |
| `shell.c` | `instructions:u` | 140,904,857 | 140,928,528 (+0.017%) |
| `shell.c` | `branch-misses:u` | 919,371 | 923,954 |

Main's and head's objects of these two units are identical in every run.

## Correctness

- `names-in-places.py ARM...` puts 43 expressions with a name in them in 14 places that take an integer constant, in and out
  of a function, and reads the value by clang, gcc and each arm (`names-in-places.txt`: clang/gcc/main/head/head's optimizer).
  Outside the 167 cells whose array may be one of variable length (buster#5560), main reads a wrong value in 149 of 967 and
  accepts 89 that clang and gcc refuse. Head's `buster-wf-cc` reads none wrong and accepts 6, all alignments whose folded
  value is right. The optimizer's two wrong ones have `__builtin_constant_p(3)` in an offsetof, which it always takes as 0.
- `fuzz-names.py FIRST LAST ARMS` compares random expressions that have a variable in operands evaluated or not with clang, in
  five places. On 8000 to 10999, head's compilers differ from clang only for `sizeof(char[...])` at file scope, which clang
  refuses for any variable in the bound, evaluated or not (136 of 3,000). Main differs on 1,267.
- The paths in both are the session's scratch directory.
