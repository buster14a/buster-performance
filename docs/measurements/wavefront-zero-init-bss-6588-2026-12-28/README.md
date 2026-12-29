# Zero initializers in .bss: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6827](https://github.com/buster14a/buster/pull/6827), issue #6588

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0013 | 1.0060 | 1.0016 |
| `buster-cc` | shell | 1.0022 | 1.0064 | 1.0018 |
| `buster-opt -O2` | sqlite3 | 1.0008 | 1.0076 | 0.9991 |
| `buster-opt -O2` | shell | 0.9998 | 1.0058 | 1.0000 |

Head `9e929e946b8edc7f5467d9984680c25de8a4b2a2`, base `03f38a67a92a9083f8ca777c133c8eead8d68a85`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=03f38a67a92a build/wf_bench --sweep build DIR INPUTS 9e929e946b8e
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=03f38a67a92a build/wf_bench --sweep build DIR INPUTS 9e929e946b8e
```
