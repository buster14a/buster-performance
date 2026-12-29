# Produced defined in conditions (#6197): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6941](https://github.com/buster14a/buster/pull/6941), issue #6197

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0025 | 1.0095 | 0.9996 |
| `buster-cc` | shell | 1.0012 | 1.0049 | 1.0014 |
| `buster-opt -O2` | sqlite3 | 1.0008 | 1.0084 | 1.0014 |
| `buster-opt -O2` | shell | 1.0006 | 1.0061 | 0.9983 |

Head `2680d9bb52fc1ad185a7c30a8596443f29bf0288`, base `02ab6632c248211c16316ff36e556dc2bcec9471`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 2680d9bb52fc
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 2680d9bb52fc
```
