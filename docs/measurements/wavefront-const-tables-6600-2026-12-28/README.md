# Constant tables in local initializers: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6748](https://github.com/buster14a/buster/pull/6748), issue #6600

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 0.9985 | 1.0013 | 1.0000 |
| `buster-opt -O2` | shell | 1.0007 | 1.0027 | 0.9994 |

The manifests name the revisions: each driver was timed at the branch as it was then, and only merges of main came between. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=1c0dde194b39 build/wf_bench --sweep build DIR INPUTS 38ddb7686de4
```
