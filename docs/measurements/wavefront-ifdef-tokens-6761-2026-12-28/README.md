# Tokens behind #ifdef: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6873](https://github.com/buster14a/buster/pull/6873), issue #6761

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9988 | 1.0027 | 1.0020 |
| `buster-cc` | shell | 1.0027 | 1.0074 | 1.0021 |
| `buster-opt -O2` | sqlite3 | 0.9996 | 1.0056 | 0.9992 |
| `buster-opt -O2` | shell | 1.0003 | 1.0049 | 1.0005 |

Head `47a4da9ddd356374217ac713ea765ea134794bed`, base `ab7cef339dac41f25d8f6b32abc0002545110db7`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=ab7cef339dac build/wf_bench --sweep build DIR INPUTS 47a4da9ddd35
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=ab7cef339dac build/wf_bench --sweep build DIR INPUTS 47a4da9ddd35
```
