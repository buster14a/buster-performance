# Frame placement of the most used locals: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6751](https://github.com/buster14a/buster/pull/6751), issue #6314

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0008 | 1.0057 | 0.9992 |
| `buster-opt -O2` | shell | 1.0000 | 1.0023 | 1.0007 |

Head `016599c986c71dd8f27a079cf192c352d5aae1a1`, base `c7289836d48750e1e4cf15cc974d41a0ed3988ac`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=c7289836d487 build/wf_bench --sweep build DIR INPUTS 016599c986c7
```
