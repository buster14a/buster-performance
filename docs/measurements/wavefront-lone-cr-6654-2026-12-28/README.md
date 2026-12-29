# Carriage returns as line ends: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6858](https://github.com/buster14a/buster/pull/6858), issue #6654

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0020 | 1.0065 | 0.9994 |
| `buster-cc` | shell | 1.0039 | 1.0092 | 1.0036 |
| `buster-opt -O2` | sqlite3 | 1.0002 | 1.0072 | 0.9993 |
| `buster-opt -O2` | shell | 1.0005 | 1.0039 | 1.0008 |

Head `6f095043738c4261dc73b5a98bc4de0c6ff1d3d5`, base `dcd5860e20eb70346ad65de344049c9fd8840783`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=dcd5860e20eb build/wf_bench --sweep build DIR INPUTS 6f095043738c
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=dcd5860e20eb build/wf_bench --sweep build DIR INPUTS 6f095043738c
```
