# Comma inside ?: of #if: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6755](https://github.com/buster14a/buster/pull/6755), issue #6636

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0004 | 1.0056 | 0.9978 |
| `buster-cc` | shell | 1.0012 | 1.0047 | 1.0007 |
| `buster-opt -O2` | sqlite3 | 0.9996 | 1.0034 | 1.0010 |
| `buster-opt -O2` | shell | 0.9997 | 1.0035 | 0.9995 |

Head `321dbfaa55fbd51436e5e72fa2555651c3df1f30`, base `5de6907c375d2f6da685936db1c443c2a1d849b8`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=5de6907c375d build/wf_bench --sweep build DIR INPUTS 321dbfaa55fb
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=5de6907c375d build/wf_bench --sweep build DIR INPUTS 321dbfaa55fb
```
