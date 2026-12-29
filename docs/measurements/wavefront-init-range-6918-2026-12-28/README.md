# Range designators in tables: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6925](https://github.com/buster14a/buster/pull/6925), issue #6918

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9983 | 1.0015 | 1.0025 |
| `buster-cc` | shell | 0.9986 | 1.0020 | 1.0012 |
| `buster-opt -O2` | sqlite3 | 1.0013 | 1.0079 | 0.9991 |
| `buster-opt -O2` | shell | 1.0014 | 1.0057 | 1.0015 |

Head `9621cfe2d584365242692cae6d185720790a8d44`, base `b632f43fc5b1ae4a24849e46c927321108643ff3`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=b632f43fc5b1 build/wf_bench --sweep build DIR INPUTS 9621cfe2d584
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=b632f43fc5b1 build/wf_bench --sweep build DIR INPUTS 9621cfe2d584
```
