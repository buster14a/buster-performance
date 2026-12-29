# One walk for the values of initializers (buster#6202, slice C5)

Change: [buster#6916](https://github.com/buster14a/buster/pull/6916). `wf_init_next` says where each value of an initializer goes, for static objects, automatic ones and the count of an unsized array's elements. Three
walks did that before. It fixes buster#5607, #6890, #6912 and #6913.

| directory | head | base | result |
| --- | --- | --- | --- |
| `sweep-cc/` | `f9f7673da` | `533335c94` | `buster-cc`, seven corpora: within the 1% gate. Means 0.9994 (lua33) to 1.0056 (raddbg), slowest placement 1.0086 (raddbg) |
| `sweep-opt/` | the same | the same | `buster-opt -O2`, five corpora: within the 1% gate. Means 0.9986 (ctest220) to 1.0009 (musl1336), slowest placement 1.0083 (sqlite3) |

`report.md` has the tables, `ARCHIVED.tsv` says where the raw samples are.

**The head that was queued is `33377be45`,** two merges of `main` later (`4e00ea1a9`, then `fa9748128`), with the same patch. Instructions, counted with callgrind on AVX2 builds (`BUSTER_HOST_ARCH=v3`) of
`buster-cc`, show that the comparison holds for it, too:

| unit | `f9f7673da` over `533335c94`, the pair that was timed | `37d1b255d` over `4e00ea1a9` | `33377be45` over `fa9748128` |
| --- | --- | --- | --- |
| `shell.c` | 1.0018 | 1.0017 | 1.0016 |
| `lnk.c` | 1.0013 | 1.0012 | 1.0012 |
| `sqlite3.c` | 1.0033 | 1.0029 | 1.0029 |
| `raddbg_main.c` | 1.0047 | 1.0046 | 1.0045 |

`tests/callgrind-by-function.py` lists them by function. The first port cost 2.1% on `raddbg_main.c`: it asked the vector lanes for tables once for each value, where the old walk asked at every step.

**Random tests against clang,** `tests/`. They are one-off scripts with paths of the container that they ran in.

| script | what it makes | result |
| --- | --- | --- |
| `inits.py SEED SECONDS NEW [BASE] [-O2]` | random types (unions, anonymous members, bit-fields, vectors, empty and packed structures) and initializers for them, in every storage class. `ROWS=n` makes long static tables | 94,080 objects at `72fea3227` and 11,880 at `33377be45`; what differs is clang's own. It found buster#6912 |
| `rows.py SEED DRIVERDIR [-O2]` | tables of rows with strings, labels and numbers, 40% of them with a designator, more than half of those ranges | 58,480 tables, and 25,440 at `33377be45`, with none wrong; `main` at `b632f43fc` has 2,584 wrong of 16,840 (buster#6918) |
| `trials.py N DRIVERDIRS` | 17 places for an expression and 14 initializers, `N` times in one unit. Many are tried as a constant and fail inside | 476 programs like gcc's. It came from the review: 257 failed trials with a range had filled a table |
| `batch.py DRIVERDIR` | random initializers in headers that several files of a batch share | 120 files, one lane and four: the objects that each file gives alone |
| `zero.py` | arrays without elements and elements without a size | clang accepts 78 of 100, and both drivers agree on all of them |
