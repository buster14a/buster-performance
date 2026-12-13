# Directory descriptors for sources (buster `3fa61c2ad`) and the gate rows

**The change.** A batch now opens each source with `openat` on a cached descriptor of its directory, instead of
walking the absolute path.

**Timing.**

- Same binary with the descriptors off (`pb-dfd-*.raw`): musl 0.9954, c-testsuite 0.9882.
- Against `182d332fe` at three placements (`pb-dfdf-*.raw`; each ratio is new against head at the same placement):
  - musl 0.9916, 0.9904 and 0.9916, now 34.42–34.58 ms;
  - c-testsuite 0.9817, 0.9904 and 0.9842.

**Checks:**

- the musl batch's objects are identical in two orders;
- batch equals single in three orders for musl and syn (`bvs-dfdf-*.txt`);
- single-unit objects are identical for 1,592 units (`fixcmp-dfdf.txt`);
- `wf_gates` passes (`dfdf-gates.txt`).

**Compositional replay leaves single units alone** (`pair-cmpf-sqlite.raw`). Cold `sqlite3.c` against `cf7fdf3ed`
at three placements reads 1.0109, 0.9934 and 0.9977, with +14 K user instructions (+0.01%) and identical objects.

## Gate rows at `3fa61c2ad` (`m2-dfdf/`, pad 0)

| row | gate | now | met |
|---|---|---|---|
| `sqlite3.c` cold | | 10.295 ms, 0.923 GB/s | |
| `syn_macros_heavy` | 42 ms | 31.20 ms | yes |
| `raddbg-assets.c` | 1.04 ms | 0.690 ms | yes |
| 500 empty units, a process each | 66.8 ms | 42.19 ms | yes |
| c-testsuite, a process each | 50.6 ms | 41.69 ms | yes |
| Lua, a process each | 37.4 ms | 33.23 ms | yes |
| musl, a process each | 520 ms | 403.6 ms | yes |
| c-testsuite, one process | 4.36 ms | 2.962 ms | yes |
| Lua, one process | 14.9 ms | 11.13 ms | yes |
| **musl, one process** | **35 ms** | **34.25 ms** | **yes** (48.33 ms at `e5cdfa78c`) |
| `syn_headers_200`, one process | 3.2 ms | 2.092 ms | yes |
| `sqlite3.c` cold kernel cycles | 4.5 M | 4.58 M | no |

**Still unmet:** the cold kernel-cycle row and the stage-cycle gates.
