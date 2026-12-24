# Structures that wait for themselves (buster#6086)

2026-12-24, Ryzen 7 9700X, `buster-wf-opt -O2`. **RAD's `radbin` runs 2.1 times as fast and `radlink` 1.7 times, because structures go straight to where they are needed and copies move 8 bytes at a time.** The pull request is
buster14a/buster's for #6086.

## The final version

M user cycles, medians over two placements, 6 to 11 rounds (`tables-final.txt`, `raw/final`). `main` is `91f4af9aa`.

| | `main` | #6086 | to `main` | `-O0` | clang -O2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `radlink`, 241 Windows objects | 4,906 | 2,889 | 0.589 | | 1,325 |
| `radbin --rdi` | 637 | 297 | 0.467 | 375 | 108 |
| speedtest1, size 25 | 1,746 | 1,750 | 1.003 | | 1,207 |
| Lua: arithmetic, calls, closures, strings, tables | | | 1.003, 0.927, 0.984, 0.992, 0.999 | | 0.71 to 0.56 |
| Loops with 16- and 32-byte intrinsics | | | 0.97 to 1.00 | | |

**Loads that wait for an earlier store** (`ls_bad_status2.stli_other`, `raw/final/waiting-loads.txt`), one placement:

| M | `-O0` | `main` | #6086 | clang -O2 |
| --- | ---: | ---: | ---: | ---: |
| `radbin` | 5.05 | 35.83 | 7.94 | 8.87 |
| #6086's program, 50 M calls | 0.01 | 50.00 | 0.00 | 0.00 |
| the same, M cycles | 260 | 1,587 | 252 | 200 |

**Bytes of `.text`:**

| | `lnk.c` | `radbin_main.c` | `raddbg_main.c` | `raddbg_server_main.c` | `metagen_main.c` | `sqlite3.c` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `main` | 1,058,272 | 633,011 | 3,539,968 | 206,029 | 132,546 | 889,559 |
| #6086 | 939,881 | 567,475 | 3,279,184 | 183,789 | 117,301 | 889,351 |
| clang -O2 | 940,450 | 445,309 | 2,365,243 | 133,271 | 71,557 | 970,323 |

## Which part does what

The prototype on `a4b4b48fd` (`tables-prototype.txt`, `raw/prototype`), M cycles:

| | `radlink` | `radbin` | #6086's program |
| --- | ---: | ---: | ---: |
| `main` | 4,929 | 629 | 1,588 |
| 8-byte pieces alone | 3,406 | 381 | 279 |
| Direct paths alone, copies 16 bytes at a time | 3,035 | 303 | 301 |
| Both, pieces of 8 up to 16 bytes | 2,895 | 303 | 307 |
| **Both, up to 32 bytes** | **2,880** | 304 | 306 |
| Both, up to 64 bytes | 2,994 | 308 | 306 |

**The register** (`scripts/pieces.c`, `raw/pieces.txt`): handing on 16 bytes that were just stored in two halves, cycles a round.

| | Each round needs the last | Independent rounds |
| --- | ---: | ---: |
| One load and store of 16 | 24.0 | 17.3 |
| Two of 8 through a general register | 2.0 | 2.0 |
| `movq` and `movhps`, one store of 16 | 19.0 | 1.7 |

**Vectors must not be cut.** With 8-byte pieces for every copy up to 32 bytes, loops with 32-byte intrinsics took 3.5 (`find32`) and 2.1 (`sum32`) times as many cycles, because C's 32-byte vectors are in memory and their operators load 16 bytes at a time.
Deciding by alignment fixed the first loop but not the second, whose vector is loaded through a type aligned to 1. So the compiler's IR says which copies are of a vector.

## Where such copies came from

16-byte loads whose bytes were stored in two halves just before, counted in the objects of buster#6267's code:

| | `lnk.c` | `radbin_main.c` | clang -O2, `lnk.c` |
| --- | ---: | ---: | ---: |
| Result of a call | 1,958 | 1,436 | 36 |
| Parameter | 514 | 171 | 0 |
| Fields stored one by one | 334 | 87 | 50 |

## Compile time of the pull request (buster#6294)

`wf_bench --sweep` at eight placements, head `0c8304142` over its base `98cfd653d` (`sweep/report.txt`): `sqlite3.c` 0.9983, `shell.c` 1.0006, Lua 0.9992, `raddbg_main.c` 0.9913, `radbin_main.c` 0.9919 and `lnk.c` 0.9911. The slowest placement reads 1.0048.

## Faults

`scripts/faults86.py` takes one of 26 conditions out of the new code at a time. All are caught: by the program's output, by the compiler's own checker, by the generated functions, or by a look at the object.

## Method

`scripts/hold.sh` runs one comparison in one hold of the 9700X's lock, with a fresh copy of each program and the arms in rotated order; `med.py` takes the medians. `build-link.sh` and `build-progs.sh` build the programs with 0 and 16 bytes in front of the
code. All arms' outputs have the same hashes. The Windows objects are those of `wavefront-inline-programs-6090-2026-12-24`.
