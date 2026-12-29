# Headers replayed with current macros: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6845](https://github.com/buster14a/buster/pull/6845), issue #6840

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9991 | 1.0011 | 1.0003 |
| `buster-cc` | shell | 0.9990 | 1.0007 | 0.9985 |
| `buster-opt -O2` | sqlite3 | 0.9983 | 1.0047 | 1.0015 |
| `buster-opt -O2` | shell | 0.9985 | 1.0013 | 0.9978 |

The manifests name the revisions: each driver was timed at the branch as it was then, and only merges of main came between. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=7f2bd8511d79 build/wf_bench --sweep build DIR INPUTS a8926bda6a08
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=7f2bd8511d79 build/wf_bench --sweep build DIR INPUTS a8926bda6a08
```
