# Names as of the definition: compile time and checks

[buster#6089](https://github.com/buster14a/buster/issues/6089), the third pull request. In `buster-wf-opt` a function sees the names
that were declared before it. A log keeps what later declarations change ([design](https://github.com/buster14a/buster/blob/main/docs/wavefront-one-front-end.md)).

## Compile time

One `wf_bench --sweep` of `buster-wf-opt -O2` on the Ryzen 7 9700X, head `038cd0ea3` over `bd8de32dd`, which has the second pull
request (`table.md`, `manifest`, `run.log`; the samples were `raw.tar.xz`, see `ARCHIVED.tsv`):

| | Mean of eight placements | Slowest |
| --- | ---: | ---: |
| `sqlite3.c` | 0.9980 | 1.0014 |
| Lua, 33 files | 1.0039 | 1.0085 |
| `radbin_main.c` | 1.0013 | 1.0057 |
| `lnk.c` | 0.9997 | 1.0034 |

Later commits merge `main` with the new inliner, #6267, and take the names of each function while its callees are looked for.

## What each name means

`scripts/namecheck.py` patches a tree so that the driver compares what every identifier of every stored body means when the body is
stored and when it is read. `scripts/nk.sh` runs it at `477d04d64`:

| | Units | Names | Differ |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 1 | 287,416 | 0 |
| Lua | 34 | 80,866 | 0 |
| c-testsuite | 220 | 8,224 | 0 |
| fixtures | 388 | 861,389 | 0 |
| the `names` suite | 100 | 750 | 0 |
| the RAD Debugger's programs | 5 | 1,302,940 | 0 |

"Other bits" in its output are the ones that stay the end of the file's: where an object is, linkage, `weak` and visibility.

`scripts/ordv2.sh` prints what both drivers and an older `buster-wf-opt` say of units, one a line. It was used for the order of errors in
callers and callees in the second pull request.
