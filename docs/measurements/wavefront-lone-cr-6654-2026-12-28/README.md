# Carriage returns as line ends: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6858](https://github.com/buster14a/buster/pull/6858), issue #6654

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0007 | 1.0054 | 1.0019 |
| `buster-cc` | shell | 1.0011 | 1.0043 | 1.0040 |
| `buster-opt -O2` | sqlite3 | 0.9990 | 1.0030 | 1.0008 |
| `buster-opt -O2` | shell | 1.0004 | 1.0058 | 1.0014 |

Head `b2636ee19c32908e8a9e08280a744504d2cfec71`, base `533335c94d269cc582e6cfe1a832c3bf43098853`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=533335c94d26 build/wf_bench --sweep build DIR INPUTS b2636ee19c32
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=533335c94d26 build/wf_bench --sweep build DIR INPUTS b2636ee19c32
```
