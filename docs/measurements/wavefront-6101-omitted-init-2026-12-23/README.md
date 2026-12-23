# Wavefront: `c ?: b` in floating and address initializers (buster#6101)

Main `8278bc1bd` (the merge base) against `f74e2e8a1`, `buster-wf-cc`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, one hold a unit, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256. `wf_bench --check-placements` passed for both sets.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main:

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.230 ms | 1.0010 | 1.0060 | 0.12% |
| `sqlite3.c` | p16 | 9.216 ms | 1.0009 | 1.0009 | 0.11% |
| `sqlite3.c` | p32 | 9.269 ms | 0.9963 | 0.9990 | 0.89% |
| `sqlite3.c` | p48 | 9.237 ms | 0.9976 | 0.9992 | 0.60% |
| `sqlite3.c` | p1040 | 9.245 ms | 1.0000 | 1.0009 | 0.37% |
| `sqlite3.c` | mean | | 0.9992 | 1.0012 | |
| `shell.c` | p0 | 3.349 ms | 1.0018 | 1.0037 | 0.19% |
| `shell.c` | p16 | 3.350 ms | 0.9994 | 1.0007 | 0.41% |
| `shell.c` | p32 | 3.353 ms | 1.0011 | 1.0032 | 0.23% |
| `shell.c` | p48 | 3.344 ms | 1.0026 | 1.0013 | 0.13% |
| `shell.c` | p1040 | 3.357 ms | 1.0045 | 1.0067 | 0.14% |
| `shell.c` | mean | | 1.0019 | 1.0031 | |

The 1% gate holds at every placement; the largest head ratio is `shell.c` at p1040, 1.0045.

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,343,209 | 104,345,957 (+0.003%) |
| `sqlite3.c` | `branch-misses:u` | 657,332 | 656,295 |
| `shell.c` | `instructions:u` | 36,105,782 | 36,106,051 (+0.001%) |
| `shell.c` | `branch-misses:u` | 213,835 | 214,961 |

Main's and head's objects are identical in every run.

## Correctness

- `fuzz-initializers.py FIRST LAST ARMS SHOW` compares 40 random static objects a seed with clang: floating and pointer
  initializers with nested `c ?: b` and `c ? a : b`. On seeds 0 to 159 and 200 to 299 (10,400 objects), each of head's
  compilers differs on one, seed 277's, whose conversion of 4294967295.0 to `int` is undefined; main differs from clang on it
  without `?:` too.
- `initializer-places.py ARM...` puts 87 expressions in eight places each. Main refuses 585 of the 696 and has 14 wrong, 7 of
  them null function pointers. Head refuses 13 (buster#6111, buster#6112) and has 3 wrong (buster#6110), all older faults.
- `deep-initializers.py` nests 1 to 100 operators: `.` right, `X` wrong, `R` refused. Main has null pointers from 33.
- The paths in all three are the session's scratch directory.
