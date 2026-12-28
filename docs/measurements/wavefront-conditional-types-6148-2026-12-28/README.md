# The type of `?:` between two pointers (buster#6148, part of buster#6229)

Final head `9d476a1d7` of [buster14a/buster#6653](https://github.com/buster14a/buster/pull/6653) over `main`'s `100934651`, December 28, 2026.
Earlier heads were `f5fc8b1c2` and `93aa775b4`, both over `c9324994a`.

**What changed:** `buster-opt` takes the type of a `?:` between two pointers from C's rule (C17 6.5.15p6), and pointers from `?:`, `&` and
`__typeof__` in a function keep `volatile`. `buster-cc` no longer takes `(x, (void *)0)`, `({ (void *)0; })` and `(T)0`, with
`typedef const void *T;`, for null pointer constants. `f5fc8b1c2` did the same for `(x, (void *)(2 - 2))`, and made
`(void *)((int)0.0 * 2)` one. After it, `buster-opt` refuses `fp[1][1]` with fp a pointer to a function.

## Speed

`wf_bench --sweep` on the Ryzen 7 9700X, eight placements, all within the 1% gate:

| Head | Driver | Means | Slowest placement | Files |
| --- | --- | --- | --- | --- |
| `9d476a1d7` | `buster-cc`: sqlite3, shell | 1.0011, 1.0000 | 1.0021 | `sweep-cc-9d476a1d7/` |
| `9d476a1d7` | `buster-opt -O2`: sqlite3, shell | 0.9994, 0.9998 | 1.0049 | `sweep-opt-9d476a1d7/` |
| `f5fc8b1c2` | `buster-cc`: sqlite3, shell | 1.0011, 1.0000 | 1.0048 | `sweep-cc-f5fc8b1c2/` |
| `f5fc8b1c2` | `buster-opt -O2`: sqlite3, shell, lua33, raddbg | 1.0009, 1.0008, 1.0010, 1.0005 | 1.0040 | `sweep-opt-f5fc8b1c2/` |
| `93aa775b4` | `buster-cc`: sqlite3, shell | 1.0015, 1.0003 | 1.0082 | `sweep-cc/` |
| `93aa775b4` | `buster-opt -O2`: sqlite3, shell, lua33, raddbg | 0.9990, 1.0007, 0.9986, 0.9999 | 1.0046 | `sweep-opt/` |

Each directory has the table, the manifest, the samples and the log.

**Another load during `sweep-cc-9d476a1d7`:** another session ran nine short links without the lock, about 0.2 s in all on up to eight lanes, between
14:46:45 and 14:46:55 UTC. By the files' times that is while p528, p1056 and p1584 ran. The result stands: there, 10 of 800 runs were
more than 5% over their copy's median, and with the medians of `main`'s copies moved down by four runs each, the worst ratio is 1.0037. The five other
placements read at most 1.0019. `programs/overlap.py`, run in the directory of the unpacked samples, prints this.

## Programs

`programs/run.sh FILE.c DIR` builds and runs a program with clang, gcc and the drivers in DIR, and `cmpf.sh` compares each with clang's output.

| Program | What it asks | Result at the head |
| --- | --- | --- |
| `issue.c` | the issue's programs, and calls through a pointer without a prototype beside one with it | as clang, but for two pairs that share a type word |
| `forms.c` | 366 selections with 70 spellings of a null pointer, evaluated | 15 differ in both drivers, each with `__extension__ (void *)0`, where they have gcc's answer. At `93aa775b4`, `buster-cc` had 10 more, `(x, (void *)(2 - 2))` and `(void *)((int)0.0 * 2)` |
| `nested.c` | `?:` with a null pointer inside `sizeof` and `__typeof__` beside an evaluated one | 4 where clang and gcc say 4 when evaluated; inside `sizeof` only a zero that is spelled out counts, as at the base (buster#6158) |
| `cross.py` | 43 pointer types with each other and with null pointers, 2,177 pairs, the condition true and false | both drivers agree; 10 differ from clang, 4 of them with gcc's answer |
| `atp.c` | `_Atomic` and volatile pointer objects, structs that are complete later, an inlined function | as clang |
| `atq.c`, `atv.c` | `?:` between pointers to the `_Atomic` pointers, structs and 16-byte types of buster#6649, built from `62e879409` + `f5fc8b1c2` + `c620740e6` with `runa.sh` | `atq.c`: 100 lines as clang's and gcc's, and with `cnt.py` as many atomic operations in each function as clang's. `atv.c`: each read of a volatile one that nobody uses is there |
| `vol4.c`, `amp.c`, `tq.c` | with `vol.sh`: functions with fewer memory accesses than clang's | none of `vol4.c`; `amp.c` only `y8`, whose accesses are in the frame, which the script leaves out; `tq.c`: `t5` and `tb` have `__typeof__` in a parameter and at file scope, which still loses `volatile` (`t6` and `t7` too at `-O1`); `t1`, `t2`, `t3`, `t8` and `tj` have the read, and count one less for the frame or for clang's address of an extern object |

The 1,600 selections of `../wavefront-types-6202-2026-12-24/selections/npc.py`: `buster-opt` had 636 wrong at the base and has none now.

`fdiff.py A.o B.o LINES` shows which functions of two objects differ. Of the corpora, one does: SQLite's `walFindFrame` at `-O2`.
