# Leaner parenthesis search: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6747](https://github.com/buster14a/buster/pull/6747), issue #6546

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 0.9983 | 1.0013 | 0.9994 |
| `buster-opt -O2` | shell | 0.9988 | 1.0042 | 1.0006 |

Head `814b5d5192929e73fa8f11acacb06dbf443646ec`, base `1c0dde194b39256dc6b379df161d38f92b5c9aca`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=1c0dde194b39 build/wf_bench --sweep build DIR INPUTS 814b5d519292
```
