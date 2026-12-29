# Findings of the token fuzzer: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6736](https://github.com/buster14a/buster/pull/6736), issue #6723

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9992 | 1.0030 | 0.9997 |
| `buster-cc` | shell | 0.9984 | 1.0014 | 1.0021 |
| `buster-opt -O2` | sqlite3 | 1.0001 | 1.0040 | 1.0011 |
| `buster-opt -O2` | shell | 1.0002 | 1.0043 | 0.9986 |

The manifests name the revisions: each driver was timed at the branch as it was then, and only merges of main came between. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=927f77cf7b68 build/wf_bench --sweep build DIR INPUTS c7665f88c2f8
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=927f77cf7b68 build/wf_bench --sweep build DIR INPUTS c7665f88c2f8
```
