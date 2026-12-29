# Long initializers with several declarators, union casts, missing returns (#6458 #6699 #6215): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6963](https://github.com/buster14a/buster/pull/6963), issue #6458

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0008 | 1.0067 | 1.0019 |
| `buster-cc` | shell | 1.0011 | 1.0044 | 1.0024 |
| `buster-opt -O2` | sqlite3 | 1.0006 | 1.0041 | 0.9992 |
| `buster-opt -O2` | shell | 1.0006 | 1.0051 | 0.9997 |

Head `1d9c853d3cb5aea0d28d8cef24d2be1d977aebe9`, base `556844189f71ea4ccfd11f4d89736a6831784ef3`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=556844189f71 build/wf_bench --sweep build DIR INPUTS 1d9c853d3cb5
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=556844189f71 build/wf_bench --sweep build DIR INPUTS 1d9c853d3cb5
```
