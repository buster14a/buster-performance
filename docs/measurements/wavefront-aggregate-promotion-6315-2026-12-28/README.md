# Aggregates and small scalars kept in registers: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6525](https://github.com/buster14a/buster/pull/6525), issue #6315

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0046 | 1.0096 | 0.9987 |
| `buster-opt -O2` | shell | 1.0048 | 1.0093 | 1.0010 |

Head `27181d93ea3adf3277525a997a29101330ed0954`, base `614ae0361648b2f23b0db3a6a6ce954d65cc0d50`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=614ae0361648 build/wf_bench --sweep build DIR INPUTS 27181d93ea3a
```
