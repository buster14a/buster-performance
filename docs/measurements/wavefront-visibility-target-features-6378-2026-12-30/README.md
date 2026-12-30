# Visibility in blocks (buster#6378) and target features of always_inline calls (buster#6252): compile time

30 December 2026 · Ryzen 7 9700X · [PR #7003](https://github.com/buster14a/buster/pull/7003), issue #6378

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0003 | 1.0036 | 1.0019 |
| `buster-cc` | shell | 0.9989 | 1.0019 | 1.0039 |
| `buster-opt -O2` | sqlite3 | 1.0000 | 1.0043 | 0.9997 |
| `buster-opt -O2` | shell | 1.0003 | 1.0070 | 1.0011 |
| `buster-cxx` | headers | 1.0011 | 1.0045 | 1.0026 |

Head `15d03c34aa93168e2e21778f9a944b7452dc469c`, base `fe5ef8b7dd59b4d03bf7c7daef390f99f35c69e6`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=fe5ef8b7dd59 build/wf_bench --sweep build DIR INPUTS 15d03c34aa93
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=fe5ef8b7dd59 build/wf_bench --sweep build DIR INPUTS 15d03c34aa93
BUSTER_SWEEP_DRIVER=buster-cxx BUSTER_SWEEP_BASE=fe5ef8b7dd59 build/wf_bench --sweep build DIR INPUTS 15d03c34aa93
```
