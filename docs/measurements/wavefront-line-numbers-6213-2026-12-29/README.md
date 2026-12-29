# Line numbers behind macros (#6213): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6934](https://github.com/buster14a/buster/pull/6934), issue #6213

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0020 | 1.0057 | 0.9994 |
| `buster-cc` | shell | 1.0031 | 1.0054 | 1.0015 |
| `buster-opt -O2` | sqlite3 | 0.9993 | 1.0044 | 0.9995 |
| `buster-opt -O2` | shell | 0.9988 | 1.0021 | 1.0014 |

Head `8a46049413660704b8c47a329e2dec4e047c8be4`, base `02ab6632c248211c16316ff36e556dc2bcec9471`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 8a4604941366
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 8a4604941366
```
