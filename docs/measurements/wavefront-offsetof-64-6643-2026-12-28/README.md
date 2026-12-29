# 64-bit offsetof values: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6792](https://github.com/buster14a/buster/pull/6792), issue #6643

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0003 | 1.0021 | 0.9997 |
| `buster-cc` | shell | 0.9988 | 1.0013 | 1.0009 |
| `buster-opt -O2` | sqlite3 | 1.0006 | 1.0045 | 0.9984 |
| `buster-opt -O2` | shell | 0.9996 | 1.0059 | 1.0007 |

Head `26fabe31e5c131ae40472189ae51b26707a07aea`, base `c7289836d48750e1e4cf15cc974d41a0ed3988ac`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=c7289836d487 build/wf_bench --sweep build DIR INPUTS 26fabe31e5c1
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=c7289836d487 build/wf_bench --sweep build DIR INPUTS 26fabe31e5c1
```
