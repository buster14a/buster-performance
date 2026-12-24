# A member's type from the cache

[buster#6362](https://github.com/buster14a/buster/issues/6362), [#6379](https://github.com/buster14a/buster/pull/6379). For each `p->x` B1, the front end of `buster-wf-opt`,
walked the struct's fields from the first one to find the type that the optimizer has for the field. The entry of the member cache that it had just read
holds the field's number.

## How it was found

`scripts/rec3.sh` samples user instructions with another period in each run, `scripts/recsum3.py` sums them by function. `sqlite3.c` at `-O2`, 110 runs on the
Ryzen 7 9700X, `main` at `6b009f654` against the pull request at `f2af08533`:

| Function | before | after |
| --- | ---: | ---: |
| `wf_b1_member_field_opt_ty_cold`, the walk | 7.53 M | 0.14 M |
| `wf_b1_emit_member_slow_cold` | 3.25 M | 0.95 M |
| `wf_b1_emit_member`, the fast path | 0.45 M | 3.63 M |

## Counters

`scripts/cnt.sh`, one placement, medians of 15 rounds:

| | `sqlite3.c` before | after | | Lua, 33 files, before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| user cycles, M | 203.01 | 200.16 | -1.4% | 103.03 | 102.63 | -0.4% |
| user instructions, M | 410.04 | 405.44 | -1.1% | 202.49 | 201.25 | -0.6% |
| mispredicts, M | 2.861 | 2.837 | -0.8% | 1.373 | 1.367 | -0.4% |

## Compile time

`wf_bench --sweep`, `buster-wf-opt -O2` at `f2af08533` over `main` at `6b009f654`, eight placements. Each of the 32 cells is faster than `main`:

| | `sqlite3.c` | Lua, 33 files | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: | ---: |
| mean | 0.9842 | 0.9958 | 0.9974 | 0.9942 |
| slowest placement | 0.9873 | 0.9978 | 0.9996 | 0.9960 |

`table.md`, `manifest`, `machine` and `run.log` have the rest. The samples were `raw.tar.xz`, see `ARCHIVED.tsv`. The pull request's last commit adds tests and a comment. The
driver's object file is byte for byte the one of `f2af08533`.

## The same types

`scripts/compare-with-walk.diff` makes the driver look up each type both ways and print where they differ. Over SQLite, Lua, the RAD Debugger's five programs and 450 fixtures
that's 240,735 accesses. The first version of the change differed in one fixture: a struct in a compound literal of an initializer is read twice and has each field
twice, with the types on the first ones. The last version doesn't differ.

## Tools

`scripts/ts.c` samples two programs in turn by time in a container without `perf`, `scripts/tsum.py` sums that by function. `scripts/fdiff2.py` lists the functions whose code
differs between two binaries, with symbols in place of addresses.
