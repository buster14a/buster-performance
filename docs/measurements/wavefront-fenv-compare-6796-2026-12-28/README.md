# Signalling comparisons: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6829](https://github.com/buster14a/buster/pull/6829), issue #6796

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9999 | 1.0085 | 0.9996 |
| `buster-cc` | shell | 0.9977 | 1.0010 | 1.0046 |
| `buster-opt -O2` | sqlite3 | 1.0003 | 1.0056 | 1.0012 |
| `buster-opt -O2` | shell | 0.9991 | 1.0045 | 0.9988 |

Head `230d9c66d03eca53ce4f6304ac5a28b67f70f8eb`, base `9484ea1fca1580fad62047b2f4e4bd0fb643bb53`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=9484ea1fca15 build/wf_bench --sweep build DIR INPUTS 230d9c66d03e
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=9484ea1fca15 build/wf_bench --sweep build DIR INPUTS 230d9c66d03e
```
