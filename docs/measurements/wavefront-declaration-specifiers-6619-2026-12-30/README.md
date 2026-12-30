# Declaration specifiers, restrict and _Alignas (buster#6619): compile time

30 December 2026 · Ryzen 7 9700X · [PR #7004](https://github.com/buster14a/buster/pull/7004), issue #6619

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0020 | 1.0042 | 1.0018 |
| `buster-cc` | shell | 1.0068 | 1.0096 | 1.0045 |
| `buster-opt -O2` | sqlite3 | 1.0007 | 1.0083 | 1.0007 |
| `buster-opt -O2` | shell | 0.9995 | 1.0055 | 0.9978 |
| `buster-cxx` | headers | 1.0010 | 1.0042 | 1.0016 |

Head `fe5ef8b7dd59b4d03bf7c7daef390f99f35c69e6`, base `0c50033cd134d35cdd21cc1d48d7047ffa3ca68a`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=0c50033cd134 build/wf_bench --sweep build DIR INPUTS fe5ef8b7dd59
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=0c50033cd134 build/wf_bench --sweep build DIR INPUTS fe5ef8b7dd59
BUSTER_SWEEP_DRIVER=buster-cxx BUSTER_SWEEP_BASE=0c50033cd134 build/wf_bench --sweep build DIR INPUTS fe5ef8b7dd59
```
