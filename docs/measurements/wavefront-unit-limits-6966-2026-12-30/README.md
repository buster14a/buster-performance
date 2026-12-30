# More floating constants and addresses in a unit, long member chains (#6966, #6968): compile time

30 December 2026 · Ryzen 7 9700X · [PR #6994](https://github.com/buster14a/buster/pull/6994), issue #6966

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0001 | 1.0030 | 0.9998 |
| `buster-cc` | shell | 1.0004 | 1.0041 | 1.0031 |
| `buster-opt -O2` | sqlite3 | 0.9990 | 1.0056 | 0.9996 |
| `buster-opt -O2` | shell | 0.9994 | 1.0007 | 1.0001 |

Head `9730084926e07e23668501deb7b8c63290204f35`, base `e5cb1f1a99d70623310cab0d5fc11032166a8a59`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=e5cb1f1a99d7 build/wf_bench --sweep build DIR INPUTS 9730084926e0
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=e5cb1f1a99d7 build/wf_bench --sweep build DIR INPUTS 9730084926e0
```

`limits/` has the programs of the correctness checks, run on the 4-core cloud machine:

- `g.py` writes units with 32,767 to 300,000 floating constants and up to 400,000 addresses, `dat.py` and `c.sh` compare their data
  and relocations with clang's, and `ba.sh` compares batches of them with single compiles. One unit has `_Thread_local` tables of
  1,400 and 1,700 addresses around a table of 150,000.
- `ch.py DRIVERS SEED N`: random chains of 1 to 12,000 members at different fills of the ring of micro-ops.
- `r.py`, `n.py` and `n2.py` measured the ring's fill for 91 kinds of code, with a compiler whose checks a mask switches off. Without
  the new checks 26 of them pass the end of the ring; with the four that are kept none does.
- `mut.py` builds the seven broken versions that the self-test has to refuse, and it refuses each.

`--wf-pipe` under ThreadSanitizer at a tile target of 4,096, on the units with 140,000 and 300,000 constants: no report.
