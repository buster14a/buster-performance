# Statement expressions without a value: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6852](https://github.com/buster14a/buster/pull/6852), issue #6785

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0006 | 1.0027 | 1.0003 |
| `buster-cc` | shell | 0.9978 | 0.9997 | 1.0023 |
| `buster-opt -O2` | sqlite3 | 0.9999 | 1.0033 | 0.9993 |
| `buster-opt -O2` | shell | 1.0001 | 1.0044 | 0.9999 |

Head `3406d234b4fea44e7ccda13ddf030765c94d92f7`, base `7f2bd8511d79283f72de835c1c01199c3d36a4bc`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=7f2bd8511d79 build/wf_bench --sweep build DIR INPUTS 3406d234b4fe
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=7f2bd8511d79 build/wf_bench --sweep build DIR INPUTS 3406d234b4fe
```
