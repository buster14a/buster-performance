# Declarations held back in small units: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6786](https://github.com/buster14a/buster/pull/6786), issue #6546

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0005 | 1.0022 | 1.0012 |
| `buster-opt -O2` | shell | 1.0014 | 1.0043 | 1.0000 |
| `buster-opt -O2` | lua33 | 0.9982 | 1.0039 | 1.0019 |
| `buster-opt -O2` | musl1336 | 0.9184 | 0.9233 | 1.0004 |
| `buster-opt -O2` | ctest220 | 0.9460 | 0.9530 | 0.9996 |

Head `7b915ed2cc50dd2005f93dfd9d08128fc65d73fb`, base `03f38a67a92a9083f8ca777c133c8eead8d68a85`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=03f38a67a92a build/wf_bench --sweep build DIR INPUTS 7b915ed2cc50
```
