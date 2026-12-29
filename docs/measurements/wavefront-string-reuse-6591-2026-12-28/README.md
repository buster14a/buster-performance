# Reuse of strings in static initializers: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6681](https://github.com/buster14a/buster/pull/6681), issue #6591

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0022 | 1.0039 | 0.9982 |
| `buster-cc` | shell | 1.0052 | 1.0082 | 1.0022 |
| `buster-cc` | musl1336 | 1.0009 | 1.0046 | 1.0003 |
| `buster-opt -O2` | sqlite3 | 0.9978 | 1.0020 | 0.9981 |
| `buster-opt -O2` | shell | 0.9997 | 1.0020 | 1.0006 |
| `buster-opt -O2` | musl1336 | 0.9981 | 1.0097 | 1.0024 |

Head `cc621e875c61694622335317a27190f041c4ae9e`, base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=d7d6075c3e5d build/wf_bench --sweep build DIR INPUTS cc621e875c61
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=d7d6075c3e5d build/wf_bench --sweep build DIR INPUTS cc621e875c61
```
