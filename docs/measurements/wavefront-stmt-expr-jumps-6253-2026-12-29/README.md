# Jumps from statement expressions (#6253): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6935](https://github.com/buster14a/buster/pull/6935), issue #6253

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0015 | 1.0032 | 0.9996 |
| `buster-cc` | shell | 1.0004 | 1.0040 | 1.0034 |
| `buster-opt -O2` | sqlite3 | 1.0010 | 1.0071 | 0.9985 |
| `buster-opt -O2` | shell | 0.9998 | 1.0037 | 0.9991 |

Head `033a589946a5b93ef37ff0fd5387253a03a2f051`, base `02ab6632c248211c16316ff36e556dc2bcec9471`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 033a589946a5
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=02ab6632c248 build/wf_bench --sweep build DIR INPUTS 033a589946a5
```
