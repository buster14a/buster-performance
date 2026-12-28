# The type of `?:` between two pointers (buster#6148, part of buster#6229)

Base `c9324994a`, head `93aa775b4` of [buster14a/buster](https://github.com/buster14a/buster), December 28, 2026.

**What changed:** `buster-opt` takes the type of a `?:` between two pointers from C's rule (C17 6.5.15p6), and pointers from `?:`, `&` and
`__typeof__` in a function keep `volatile`. `buster-cc` no longer takes `(x, (void *)0)`, `({ (void *)0; })` and `(T)0`, with
`typedef const void *T;`, for null pointer constants.

## Speed

`wf_bench --sweep` on the Ryzen 7 9700X, eight placements, both within the 1% gate:

| Driver | Means | Slowest placement |
| --- | --- | --- |
| `buster-cc`: sqlite3, shell | 1.0015, 1.0003 | 1.0082 |
| `buster-opt -O2`: sqlite3, shell, lua33, raddbg | 0.9990, 1.0007, 0.9986, 0.9999 | 1.0046 |

`sweep-cc/` and `sweep-opt/` have the tables, the manifests, the samples and the logs.

## Programs

`programs/run.sh FILE.c DIR` builds and runs a program with clang, gcc and the drivers in DIR, and `cmpf.sh` compares each with clang's output.

| Program | What it asks | Result at the head |
| --- | --- | --- |
| `issue.c` | the issue's programs, and calls through a pointer without a prototype beside one with it | as clang, but for two pairs that share a type word |
| `forms.c` | 366 selections with 70 spellings of a null pointer | `buster-opt`: 15 differ, each with `__extension__ (void *)0`, where it has gcc's answer. `buster-cc`: 10 more, `(x, (void *)(2 - 2))` and `(void *)((int)0.0 * 2)` |
| `cross.py` | 43 pointer types with each other and with null pointers, 2,177 pairs, the condition true and false | both drivers agree; 10 differ from clang, 4 of them with gcc's answer |
| `atp.c` | `_Atomic` and volatile pointer objects, structs that are complete later, an inlined function | as clang |
| `vol4.c`, `amp.c`, `tq.c` | with `vol.sh`: functions with fewer memory accesses than clang's | none of `vol4.c`; `amp.c` only `y8`, whose accesses are in the frame, which the script leaves out; `tq.c`: `t5` and `tb` have `__typeof__` in a parameter and at file scope, which still loses `volatile` (`t6` and `t7` too at `-O1`); `t1`, `t2`, `t3`, `t8` and `tj` have the read, and count one less for the frame or for clang's address of an extern object |

The 1,600 selections of `../wavefront-types-6202-2026-12-24/selections/npc.py`: `buster-opt` had 636 wrong at the base and has none now.

`fdiff.py A.o B.o LINES` shows which functions of two objects differ. Of the corpora, one does: SQLite's `walFindFrame` at `-O2`.
