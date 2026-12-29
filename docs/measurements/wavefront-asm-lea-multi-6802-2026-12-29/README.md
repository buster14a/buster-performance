# Extended asm: LEA operands and several instructions (#6802 #6803): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6960](https://github.com/buster14a/buster/pull/6960), issue #6802

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9970 | 1.0020 | 0.9996 |
| `buster-cc` | shell | 0.9994 | 1.0014 | 1.0020 |
| `buster-opt -O2` | sqlite3 | 1.0004 | 1.0056 | 0.9981 |
| `buster-opt -O2` | shell | 1.0003 | 1.0021 | 1.0004 |

Head `7e165961c6d332f642ff4b4f3d36422d62fa9aa7`, base `6663dfee8f35d417bc8885727e86bc0d8888ae9e`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=6663dfee8f35 build/wf_bench --sweep build DIR INPUTS 7e165961c6d3
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=6663dfee8f35 build/wf_bench --sweep build DIR INPUTS 7e165961c6d3
```
