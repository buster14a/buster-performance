# Arrays counted as empty: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6856](https://github.com/buster14a/buster/pull/6856), issue #6716

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9984 | 1.0017 | 0.9998 |
| `buster-cc` | shell | 1.0000 | 1.0026 | 1.0022 |
| `buster-opt -O2` | sqlite3 | 1.0007 | 1.0061 | 1.0007 |
| `buster-opt -O2` | shell | 1.0001 | 1.0046 | 0.9996 |

Head `edd9ece88f04f69e6f4da255c4688392c5aa2429`, base `dcd5860e20eb70346ad65de344049c9fd8840783`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=dcd5860e20eb build/wf_bench --sweep build DIR INPUTS edd9ece88f04
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=dcd5860e20eb build/wf_bench --sweep build DIR INPUTS edd9ece88f04
```
