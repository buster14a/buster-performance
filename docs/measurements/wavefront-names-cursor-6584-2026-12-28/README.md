# Names moved by a cursor: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6834](https://github.com/buster14a/buster/pull/6834), issue #6584

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0003 | 1.0029 | 0.9991 |
| `buster-cc` | shell | 1.0007 | 1.0033 | 1.0000 |
| `buster-opt -O2` | sqlite3 | 1.0008 | 1.0092 | 0.9999 |
| `buster-opt -O2` | shell | 1.0004 | 1.0043 | 0.9997 |

Head `159fd36249b83f3a551bcf66dff680dcf2769283`, base `a37a2cb1ee45edb1ad6fe91df79465bc2f5944fa`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=a37a2cb1ee45 build/wf_bench --sweep build DIR INPUTS 159fd36249b8
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=a37a2cb1ee45 build/wf_bench --sweep build DIR INPUTS 159fd36249b8
```
