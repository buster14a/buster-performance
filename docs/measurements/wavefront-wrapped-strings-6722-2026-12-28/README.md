# Wrapped string initializers: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6839](https://github.com/buster14a/buster/pull/6839), issue #6722

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9994 | 1.0042 | 1.0001 |
| `buster-cc` | shell | 1.0002 | 1.0041 | 1.0024 |
| `buster-opt -O2` | sqlite3 | 1.0015 | 1.0056 | 0.9982 |
| `buster-opt -O2` | shell | 1.0011 | 1.0068 | 0.9994 |

Head `b707ff75f6253abdc70e624c4c3d1232482ffa58`, base `5c83b556c115f67c70bf4bb2642189df5818d612`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=5c83b556c115 build/wf_bench --sweep build DIR INPUTS b707ff75f625
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=5c83b556c115 build/wf_bench --sweep build DIR INPUTS b707ff75f625
```
