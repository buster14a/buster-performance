# One time per unit for __TIME__ and __DATE__: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6805](https://github.com/buster14a/buster/pull/6805), issue #6637

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0011 | 1.0036 | 1.0001 |
| `buster-cc` | shell | 1.0002 | 1.0023 | 1.0018 |
| `buster-opt -O2` | sqlite3 | 1.0020 | 1.0053 | 0.9992 |
| `buster-opt -O2` | shell | 1.0013 | 1.0058 | 1.0000 |

Head `a115b67b06f548fe914db5c6b0884dcb26683bbe`, base `927f77cf7b68a9eb5a5a6987c9c22822f71028b7`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=927f77cf7b68 build/wf_bench --sweep build DIR INPUTS a115b67b06f5
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=927f77cf7b68 build/wf_bench --sweep build DIR INPUTS a115b67b06f5
```
