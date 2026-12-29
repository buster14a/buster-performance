# Vectors from target functions (#6793): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6928](https://github.com/buster14a/buster/pull/6928), issue #6793

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0007 | 1.0046 | 0.9995 |
| `buster-cc` | shell | 1.0013 | 1.0065 | 1.0010 |
| `buster-opt -O2` | sqlite3 | 0.9984 | 1.0014 | 0.9998 |
| `buster-opt -O2` | shell | 0.9989 | 1.0038 | 1.0003 |

Head `8af6ea52ff1a2ac417e5a618e64bd00d714f5b4e`, base `02ab6632c248211c16316ff36e556dc2bcec9471`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 8af6ea52ff1a
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 8af6ea52ff1a
```
