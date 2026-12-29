# Raw arguments of `, ## __VA_ARGS__` (#6980): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6991](https://github.com/buster14a/buster/pull/6991), issue #6980

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0001 | 1.0024 | 0.9987 |
| `buster-cc` | shell | 0.9988 | 1.0007 | 1.0039 |
| `buster-opt -O2` | sqlite3 | 0.9998 | 1.0032 | 0.9991 |
| `buster-opt -O2` | shell | 0.9997 | 1.0030 | 1.0014 |

Head `7a52d159a13e67123ea2164fb65de8a8cac18f76`, base `3204fc704949d3aaa0a97cb3308b725bf3982b03`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=3204fc704949 build/wf_bench --sweep build DIR INPUTS 7a52d159a13e
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=3204fc704949 build/wf_bench --sweep build DIR INPUTS 7a52d159a13e
```
