# Tables of labels that outlive a call

[buster#6361](https://github.com/buster14a/buster/pull/6361), part of [#6065](https://github.com/buster14a/buster/issues/6065). `buster-wf-opt` reserves a function's label table in the
frame. Where a use could tell, the function takes `-O0`'s code now.

`wf_bench --sweep`, `buster-wf-opt -O2` at `0595ba93b` over `9e7c82402` on the Ryzen 7 9700X, eight placements. Both are a merge of `main` at `ee9bb872c` with #6376 and #6379, the head
with #6361 as well:

| | `sqlite3.c` | Lua, 33 files | `radbin_main.c` | `lnk.c` |
| --- | ---: | ---: | ---: | ---: |
| mean | 1.0007 | 0.9996 | 0.9991 | 0.9995 |
| slowest placement | 1.0034 | 1.0034 | 1.0040 | 1.0028 |

A sweep of the same code over `6b009f654` read 1.0118 at one placement of `radbin_main.c`. That cell doesn't show here.

`table.md`, `manifest`, `machine` and `run.log` have the rest. The samples were `raw.tar.xz`, see `ARCHIVED.tsv`.
