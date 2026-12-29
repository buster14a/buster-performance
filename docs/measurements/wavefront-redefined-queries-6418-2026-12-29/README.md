# Redefined queries in conditions (#6418): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6946](https://github.com/buster14a/buster/pull/6946), issue #6418

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9986 | 1.0005 | 1.0003 |
| `buster-cc` | shell | 0.9980 | 1.0014 | 0.9982 |
| `buster-opt -O2` | sqlite3 | 0.9986 | 1.0051 | 0.9997 |
| `buster-opt -O2` | shell | 0.9992 | 1.0043 | 0.9989 |

Head `dcd7afed00d0677c0ba1e530270ea65f407d42a3`, base `2680d9bb52fc1ad185a7c30a8596443f29bf0288`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=2680d9bb52fc build/wf_bench --sweep build DIR INPUTS dcd7afed00d0
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=2680d9bb52fc build/wf_bench --sweep build DIR INPUTS dcd7afed00d0
```
