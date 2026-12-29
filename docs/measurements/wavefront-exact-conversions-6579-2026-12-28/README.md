# Conversions without a needless inexact flag: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6777](https://github.com/buster14a/buster/pull/6777), issue #6579

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0004 | 1.0051 | 0.9992 |
| `buster-opt -O2` | shell | 1.0005 | 1.0036 | 1.0004 |

Head `011d4ad44395fce909da2a5cfbd62d1428260a5b`, base `c7289836d48750e1e4cf15cc974d41a0ed3988ac`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=c7289836d487 build/wf_bench --sweep build DIR INPUTS 011d4ad44395
```
