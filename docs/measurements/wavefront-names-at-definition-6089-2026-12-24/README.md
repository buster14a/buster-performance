# Names as of the definition: compile time and checks

[buster#6089](https://github.com/buster14a/buster/issues/6089), the third pull request,
[#6339](https://github.com/buster14a/buster/pull/6339). In `buster-wf-opt` a function sees the names that were declared before it. A log
keeps what later declarations change ([design](https://github.com/buster14a/buster/blob/main/docs/wavefront-one-front-end.md#names-as-of-the-definition)).

## Compile time

`wf_bench --sweep` of `buster-wf-opt -O2` on the Ryzen 7 9700X at eight placements, mean and slowest:

| Head over base | `sqlite3.c` | Lua, 33 files | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: | ---: |
| 1. `038cd0ea3` over `bd8de32dd`: each move exchanges all entries in between | 0.9980, 1.0014 | 1.0039, 1.0085 | 1.0013, 1.0057 | 0.9997, 1.0034 |
| 2. `00ca5d412` over `4f511a752`: a distant callee costs its own length | 1.0009, 1.0068 | 1.0054, 1.0083 | 1.0035, 1.0060 | 1.0016, 1.0041 |
| 3. `123263194` over `1f59c3852`: only members of late structs ask, and the base has #6350 | 1.0050, 1.0075 | 1.0064, 1.0099 | 1.0049, 1.0074 | 1.0045, 1.0074 |

`table-N.md`, `manifest-N` and `run-N.log` belong to each. The samples were `raw.tar.xz`, `raw-2.tar.xz` and `raw-3.tar.xz`, see `ARCHIVED.tsv`. The
third one's head has the tree of `31bcc9b1f`, the pull request's head, and its base is `main` with the inliner for small functions, #6350.

Between the second and the third one, a member's lookup stopped asking each struct whether it is late. A mark in a byte that B1 reads there
anyway says now whether to ask.

## The cost of a distant callee

`scripts/fargen.py array N first` makes N functions that each take an `always_inline` one from the other side of N changes. In a container:

| N = 16,000 | ms |
| --- | ---: |
| `main` | 65 |
| version 1 | 1,529 |
| versions 2 and 3 | 60 |

## What each name means

`scripts/namecheck.py` patches a tree so that the driver compares what every identifier of every stored body means when the body is stored and just
before it is first read. `scripts/nk.sh` runs it over the corpora. At version 3:

| | Units | Names | Differ |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 1 | 143,755 | 0 |
| Lua | 34 | 40,433 | 0 |
| c-testsuite | 220 | 4,112 | 0 |
| fixtures | 400 | 456,436 | 0 |
| the `names` suite | 91 | 1,182 | 0 |
| the RAD Debugger's programs | 5 | 660,064 | 0 |

A planted fault, entries that are found six too late, gives 228. At version 1 the script looked twice at each body and counted 2,541,585, also
without a difference. "Other bits" in its output are the ones that stay the end of the file's: where an object is, linkage, `weak` and visibility.

## The version before against the new one

`scripts/verfuzz.py` changes a token or moves a declaration in valid files, and runs two drivers. 84,594 files through versions 1 and 2, and
through one that always takes the distant way: apart from invalid units that `-O0`'s copy can't refuse yet, one kind of lost error, arithmetic on a
pointer to a struct that is laid out later. It is fixed in version 2. `scripts/plant.py` has the faults that were planted for the units.
