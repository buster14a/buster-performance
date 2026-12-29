# Globals that stay in the object: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6820](https://github.com/buster14a/buster/pull/6820), issue #6596

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0001 | 1.0021 | 1.0013 |
| `buster-opt -O2` | shell | 1.0004 | 1.0025 | 0.9999 |

Head `3526918490c4e58cbf282e58e68eeb53be0906cb`, base `88c8aaecdabf463e1dd2dfe9e09302e85b109465`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=88c8aaecdabf build/wf_bench --sweep build DIR INPUTS 3526918490c4
```
