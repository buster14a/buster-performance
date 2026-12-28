# Rotate instructions in the optimizer: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6729](https://github.com/buster14a/buster/pull/6729), issue #6246

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 0.9996 | 1.0021 | 1.0010 |
| `buster-opt -O2` | shell | 1.0006 | 1.0038 | 1.0017 |

Head `aade8bf44ca3704b3e6381b81760d26c22918c6c`, base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=d7d6075c3e5d build/wf_bench --sweep build DIR INPUTS aade8bf44ca3
```
