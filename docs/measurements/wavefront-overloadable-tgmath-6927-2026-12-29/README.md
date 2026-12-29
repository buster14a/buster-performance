# overloadable functions and tgmath.h (#6927): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6969](https://github.com/buster14a/buster/pull/6969), issue #6927

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0045 | 1.0076 | 0.9985 |
| `buster-cc` | shell | 1.0060 | 1.0091 | 1.0026 |
| `buster-opt -O2` | sqlite3 | 1.0030 | 1.0077 | 0.9996 |
| `buster-opt -O2` | shell | 1.0041 | 1.0074 | 0.9993 |

Head `c29544af273d28f7edd0e3f3f555045ee2b255f3`, base `2603e1af7822ccf1c496eea3b613cd79ddce5d15`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=2603e1af7822 build/wf_bench --sweep build DIR INPUTS c29544af273d
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=2603e1af7822 build/wf_bench --sweep build DIR INPUTS c29544af273d
```
