# Parameter lists on redeclarations: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6866](https://github.com/buster14a/buster/pull/6866), issue #6732

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0016 | 1.0052 | 1.0005 |
| `buster-cc` | shell | 0.9998 | 1.0030 | 0.9981 |
| `buster-opt -O2` | sqlite3 | 1.0004 | 1.0056 | 1.0003 |
| `buster-opt -O2` | shell | 1.0000 | 1.0054 | 1.0003 |

Head `f2d6a890f8a199672bcca634d185fa0b62e526d9`, base `714e26d18544b9d41519eed802a8aca56e6c7a76`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=714e26d18544 build/wf_bench --sweep build DIR INPUTS f2d6a890f8a1
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=714e26d18544 build/wf_bench --sweep build DIR INPUTS f2d6a890f8a1
```
