# Returns across cleanup calls: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6825](https://github.com/buster14a/buster/pull/6825), issue #6573

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9994 | 1.0032 | 0.9995 |
| `buster-cc` | shell | 0.9999 | 1.0049 | 0.9988 |
| `buster-opt -O2` | sqlite3 | 1.0005 | 1.0055 | 0.9995 |
| `buster-opt -O2` | shell | 0.9999 | 1.0027 | 0.9990 |

Head `e8aef2ffb6748aa5a1778bc7350f1824216f1cb7`, base `622abbfeb5128eabb0e54570dde13e2820357db4`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=622abbfeb512 build/wf_bench --sweep build DIR INPUTS e8aef2ffb674
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=622abbfeb512 build/wf_bench --sweep build DIR INPUTS e8aef2ffb674
```
