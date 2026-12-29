# 16-byte atomic builtins: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6733](https://github.com/buster14a/buster/pull/6733), issue #6679

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9993 | 1.0036 | 0.9995 |
| `buster-cc` | shell | 0.9999 | 1.0046 | 1.0022 |
| `buster-opt -O2` | sqlite3 | 0.9990 | 1.0029 | 0.9985 |
| `buster-opt -O2` | shell | 1.0002 | 1.0028 | 1.0004 |

Head `8c53f0df9404eb92b712a9f966f09fd4540a3298`, base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=d7d6075c3e5d build/wf_bench --sweep build DIR INPUTS 8c53f0df9404
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=d7d6075c3e5d build/wf_bench --sweep build DIR INPUTS 8c53f0df9404
```
