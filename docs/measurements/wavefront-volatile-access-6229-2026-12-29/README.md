# Volatile accesses (#6229): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6940](https://github.com/buster14a/buster/pull/6940), issue #6229

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9989 | 1.0007 | 1.0024 |
| `buster-cc` | shell | 1.0009 | 1.0075 | 0.9999 |
| `buster-opt -O2` | sqlite3 | 1.0032 | 1.0088 | 1.0000 |
| `buster-opt -O2` | shell | 1.0035 | 1.0085 | 1.0004 |

Head `2eaa6422b48cfb732b9d338a13a6df1c930671c7`, base `2f3b487aa431bf98a4dca91527e5fc778ee83ccf`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=2f3b487aa431 build/wf_bench --sweep build DIR INPUTS 2eaa6422b48c
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=2f3b487aa431 build/wf_bench --sweep build DIR INPUTS 2eaa6422b48c
```
