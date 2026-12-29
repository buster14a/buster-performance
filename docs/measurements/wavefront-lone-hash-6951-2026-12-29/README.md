# A file that is one # (PR #6951): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6951](https://github.com/buster14a/buster/pull/6951)

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0010 | 1.0064 | 1.0000 |
| `buster-cc` | shell | 1.0004 | 1.0052 | 0.9982 |
| `buster-opt -O2` | sqlite3 | 0.9985 | 1.0043 | 1.0006 |
| `buster-opt -O2` | shell | 0.9990 | 1.0033 | 0.9993 |

Head `9f344e8089d084d658445edc7e6a97cd7790e9aa`, base `cb0bb54e4c7b1210de4b4c07e568ddb060c9c5b5`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=cb0bb54e4c7b build/wf_bench --sweep build DIR INPUTS 9f344e8089d0
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=cb0bb54e4c7b build/wf_bench --sweep build DIR INPUTS 9f344e8089d0
```
