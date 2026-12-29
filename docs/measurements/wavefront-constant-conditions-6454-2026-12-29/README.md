# Constant conditions (#6454): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6942](https://github.com/buster14a/buster/pull/6942), issue #6454

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0052 | 1.0072 | 0.9988 |
| `buster-cc` | shell | 1.0036 | 1.0069 | 1.0031 |
| `buster-opt -O2` | sqlite3 | 1.0037 | 1.0057 | 0.9996 |
| `buster-opt -O2` | shell | 1.0029 | 1.0054 | 1.0011 |

Head `833729bf90004e5e92eae90a028eaae87f1a4291`, base `3ee23462c40e13b84dbac0a42240be27fbc62bb8`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=3ee23462c40e build/wf_bench --sweep build DIR INPUTS 833729bf9000
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=3ee23462c40e build/wf_bench --sweep build DIR INPUTS 833729bf9000
```
