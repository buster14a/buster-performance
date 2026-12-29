# Names shared by labels: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6902](https://github.com/buster14a/buster/pull/6902), issue #6659

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0008 | 1.0027 | 1.0000 |
| `buster-cc` | shell | 1.0027 | 1.0058 | 1.0029 |
| `buster-opt -O2` | sqlite3 | 1.0014 | 1.0052 | 0.9993 |
| `buster-opt -O2` | shell | 1.0006 | 1.0032 | 1.0013 |

Head `836aeca0898d8b670726b88ac7049b826667f5c9`, base `0c6c3389b52f25844472e4df267617e3e55c60cc`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=0c6c3389b52f build/wf_bench --sweep build DIR INPUTS 836aeca0898d
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=0c6c3389b52f build/wf_bench --sweep build DIR INPUTS 836aeca0898d
```
