# Switches on 128-bit integers: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6730](https://github.com/buster14a/buster/pull/6730), issue #6239

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0000 | 1.0046 | 0.9982 |
| `buster-cc` | shell | 1.0001 | 1.0023 | 1.0015 |
| `buster-opt -O2` | sqlite3 | 0.9974 | 1.0004 | 0.9996 |
| `buster-opt -O2` | shell | 0.9995 | 1.0045 | 1.0009 |

Head `bc04b7538fe11d8346ba24a8f856ae6e2b8b2536`, base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=d7d6075c3e5d build/wf_bench --sweep build DIR INPUTS bc04b7538fe1
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=d7d6075c3e5d build/wf_bench --sweep build DIR INPUTS bc04b7538fe1
```
