# The type of `?:` between two pointers (buster#6148, part of buster#6229)

Base `c9324994a`, final head `f5fc8b1c2` of [buster14a/buster](https://github.com/buster14a/buster), December 28, 2026. The head before its last
commit was `93aa775b4`.

**What changed:** `buster-opt` takes the type of a `?:` between two pointers from C's rule (C17 6.5.15p6), and pointers from `?:`, `&` and
`__typeof__` in a function keep `volatile`. `buster-cc` no longer takes `(x, (void *)0)`, `({ (void *)0; })` and `(T)0`, with
`typedef const void *T;`, for null pointer constants. The last commit did the same for `(x, (void *)(2 - 2))`, and made
`(void *)((int)0.0 * 2)` one.

## Speed

`wf_bench --sweep` on the Ryzen 7 9700X, eight placements, all within the 1% gate:

| Head | Driver | Means | Slowest placement | Files |
| --- | --- | --- | --- | --- |
| `f5fc8b1c2` | `buster-cc`: sqlite3, shell | 1.0011, 1.0000 | 1.0048 | `sweep-cc-f5fc8b1c2/` |
| `f5fc8b1c2` | `buster-opt -O2`: sqlite3, shell, lua33, raddbg | 1.0009, 1.0008, 1.0010, 1.0005 | 1.0040 | `sweep-opt-f5fc8b1c2/` |
| `93aa775b4` | `buster-cc`: sqlite3, shell | 1.0015, 1.0003 | 1.0082 | `sweep-cc/` |
| `93aa775b4` | `buster-opt -O2`: sqlite3, shell, lua33, raddbg | 0.9990, 1.0007, 0.9986, 0.9999 | 1.0046 | `sweep-opt/` |

Each directory has the table, the manifest, the samples and the log.

## Programs

`programs/run.sh FILE.c DIR` builds and runs a program with clang, gcc and the drivers in DIR, and `cmpf.sh` compares each with clang's output.

| Program | What it asks | Result at the head |
| --- | --- | --- |
| `issue.c` | the issue's programs, and calls through a pointer without a prototype beside one with it | as clang, but for two pairs that share a type word |
| `forms.c` | 366 selections with 70 spellings of a null pointer | 15 differ in both drivers, each with `__extension__ (void *)0`, where they have gcc's answer. At `93aa775b4`, `buster-cc` had 10 more, `(x, (void *)(2 - 2))` and `(void *)((int)0.0 * 2)` |
| `cross.py` | 43 pointer types with each other and with null pointers, 2,177 pairs, the condition true and false | both drivers agree; 10 differ from clang, 4 of them with gcc's answer |
| `atp.c` | `_Atomic` and volatile pointer objects, structs that are complete later, an inlined function | as clang |
| `atq.c`, `atv.c` | `?:` between pointers to the `_Atomic` pointers, structs and 16-byte types of buster#6649, built from `62e879409` + `f5fc8b1c2` + `c620740e6` with `runa.sh` | `atq.c`: 100 lines as clang's and gcc's, and with `cnt.py` as many atomic operations in each function as clang's. `atv.c`: each read of a volatile one that nobody uses is there |
| `vol4.c`, `amp.c`, `tq.c` | with `vol.sh`: functions with fewer memory accesses than clang's | none of `vol4.c`; `amp.c` only `y8`, whose accesses are in the frame, which the script leaves out; `tq.c`: `t5` and `tb` have `__typeof__` in a parameter and at file scope, which still loses `volatile` (`t6` and `t7` too at `-O1`); `t1`, `t2`, `t3`, `t8` and `tj` have the read, and count one less for the frame or for clang's address of an extern object |

The 1,600 selections of `../wavefront-types-6202-2026-12-24/selections/npc.py`: `buster-opt` had 636 wrong at the base and has none now.

`fdiff.py A.o B.o LINES` shows which functions of two objects differ. Of the corpora, one does: SQLite's `walFindFrame` at `-O2`.
