# Vector shifts by a constant: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6734](https://github.com/buster14a/buster/pull/6734), issue #6150

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0006 | 1.0066 | 0.9990 |
| `buster-opt -O2` | shell | 0.9995 | 1.0021 | 0.9997 |

Head `e1d3a464206bddba84c498dd9dbce81fa5f8265e`, base `6646499aa638e9429208b84934fbba25cfb8bf89`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=6646499aa638 build/wf_bench --sweep build DIR INPUTS e1d3a464206b
```
