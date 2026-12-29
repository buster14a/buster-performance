# Aligned compound literals (#6056): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6937](https://github.com/buster14a/buster/pull/6937), issue #6056

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9992 | 1.0015 | 0.9985 |
| `buster-cc` | shell | 0.9996 | 1.0051 | 1.0030 |
| `buster-opt -O2` | sqlite3 | 0.9987 | 1.0020 | 1.0019 |
| `buster-opt -O2` | shell | 1.0013 | 1.0055 | 0.9984 |

Head `2f3b487aa431bf98a4dca91527e5fc778ee83ccf`, base `02ab6632c248211c16316ff36e556dc2bcec9471`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 2f3b487aa431
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 2f3b487aa431
```
