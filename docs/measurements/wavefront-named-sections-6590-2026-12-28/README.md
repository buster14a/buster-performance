# Named sections without a second copy: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6817](https://github.com/buster14a/buster/pull/6817), issue #6590

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9994 | 1.0053 | 0.9997 |
| `buster-cc` | shell | 0.9989 | 1.0026 | 1.0019 |
| `buster-opt -O2` | sqlite3 | 1.0005 | 1.0045 | 0.9985 |
| `buster-opt -O2` | shell | 1.0005 | 1.0039 | 0.9996 |

Head `9f0d668c080ca367efd4eeafeeb9f1cc17de29d2`, base `71b739ef79b3b0dde15d02789d35fcc3d78a53a2`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=71b739ef79b3 build/wf_bench --sweep build DIR INPUTS 9f0d668c080c
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=71b739ef79b3 build/wf_bench --sweep build DIR INPUTS 9f0d668c080c
```
