# Wavefront: arrays of variable length (buster#5560)

Main `2162cfdf3` (the merge base's compiler; the later commits on main are documentation) against buster#6138's `7281f47f0`.

- **Host:** Ryzen 7 9700X (`benchpress`), under `exclusive.sh`, pinned to CPU 2.
- **Binaries:** built in a cloud container with the pinned clang 23.1.4 and the znver5 host flags (`build.sh`), then
  stripped. `hashes.txt` has their SHA-256.
- **Run:** `gate.sh`: `wf_bench --pair --reps 25 --copies 4`, arms main, head and main-again (the A/A control).

Means of the copies' after-itself medians; ratios are to main. The objects of both units are identical from both compilers.

## `buster-wf-cc`

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 9.226 ms | 1.0032 | 1.0008 | 0.28% |
| `sqlite3.c` | p16 | 9.204 ms | 1.0015 | 0.9998 | 0.38% |
| `sqlite3.c` | p32 | 9.229 ms | 1.0078 | 0.9998 | 0.24% |
| `sqlite3.c` | p48 | 9.218 ms | 0.9968 | 1.0004 | 0.36% |
| `sqlite3.c` | p1040 | 9.230 ms | 1.0058 | 1.0047 | 0.33% |
| `sqlite3.c` | mean | | 1.0030 | 1.0011 | |
| `shell.c` | p0 | 3.342 ms | 1.0055 | 1.0025 | 0.25% |
| `shell.c` | p16 | 3.350 ms | 1.0025 | 1.0024 | 0.43% |
| `shell.c` | p32 | 3.350 ms | 1.0039 | 1.0020 | 0.43% |
| `shell.c` | p48 | 3.349 ms | 1.0011 | 1.0022 | 0.24% |
| `shell.c` | p1040 | 3.362 ms | 1.0002 | 0.9999 | 0.76% |
| `shell.c` | mean | | 1.0026 | 1.0018 | |

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 104,359,909 | 104,493,769 (+0.13%) |
| `shell.c` | `instructions:u` | 36,113,876 | 36,163,995 (+0.14%) |

## `buster-wf-opt -O2`

In `opt/`, one hold a unit and placement.

| Unit | Placement | main | head | main again | main's copy spread |
| --- | --- | --- | --- | --- | --- |
| `sqlite3.c` | p0 | 46.895 ms | 1.0005 | 1.0005 | 0.38% |
| `sqlite3.c` | p16 | 46.812 ms | 1.0047 | 0.9999 | 0.23% |
| `sqlite3.c` | p32 | 46.760 ms | 1.0040 | 1.0014 | 0.21% |
| `sqlite3.c` | p48 | 46.718 ms | 1.0028 | 0.9995 | 0.46% |
| `sqlite3.c` | p1040 | 46.722 ms | 1.0009 | 1.0002 | 0.06% |
| `sqlite3.c` | mean | | 1.0026 | 1.0003 | |
| `shell.c` | p0 | 15.477 ms | 0.9989 | 1.0034 | 0.12% |
| `shell.c` | p16 | 15.462 ms | 1.0042 | 0.9995 | 0.39% |
| `shell.c` | p32 | 15.470 ms | 1.0037 | 1.0001 | 0.09% |
| `shell.c` | p48 | 15.443 ms | 1.0041 | 1.0003 | 0.12% |
| `shell.c` | p1040 | 15.429 ms | 1.0021 | 1.0010 | 0.23% |
| `shell.c` | mean | | 1.0026 | 1.0009 | |

| Unit | Counter (`perf stat -r 10`, p0) | main | head |
| --- | --- | --- | --- |
| `sqlite3.c` | `instructions:u` | 464,412,519 | 464,544,124 (+0.028%) |
| `shell.c` | `instructions:u` | 140,936,558 | 140,996,749 (+0.043%) |

Two earlier heads were measured. At `cabdcba7d`, `buster-wf-opt` had means of 1.0053 and 1.0054 and a largest ratio of 1.0084. The checks of an array of variable
length had been inlined into `wf_sink_local_decl`, which grew from 5,975 to 7,012 bytes; out of line it is 6,086, and `fdfb1df60` had means of 1.0017 and 1.0032. `7281f47f0` adds the rest of C17's forms.

## Programs

- `random-programs.py FIRST LAST ARMS SHOW`: random programs with variably modified types, checked by clang with the address and
  undefined-behaviour sanitizers, then compiled by each arm, checked by `wf_objcheck` and compared.
- `reduce.py FILE.c ARM`: takes lines out of one while its answer stays wrong. It needs MemorySanitizer and
  `-Werror=return-type` beside the other two sanitizers, or it ends in a program without a meaning.
