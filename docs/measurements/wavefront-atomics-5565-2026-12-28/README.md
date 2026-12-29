# All atomic builtins: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6797](https://github.com/buster14a/buster/pull/6797), issue #5565

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9997 | 1.0031 | 0.9997 |
| `buster-cc` | shell | 1.0003 | 1.0037 | 1.0005 |
| `buster-opt -O2` | sqlite3 | 1.0000 | 1.0040 | 1.0006 |
| `buster-opt -O2` | shell | 0.9984 | 1.0040 | 1.0003 |

Head `b81cbde98834da478273a6765eda643ba568bf0f`, base `533335c94d269cc582e6cfe1a832c3bf43098853`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=533335c94d26 build/wf_bench --sweep build DIR INPUTS b81cbde98834
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=533335c94d26 build/wf_bench --sweep build DIR INPUTS b81cbde98834
```
