# Refusing _Float16 and __bf16: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6737](https://github.com/buster14a/buster/pull/6737), issue #6028

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0040 | 1.0063 | 0.9997 |
| `buster-cc` | shell | 1.0020 | 1.0074 | 1.0022 |
| `buster-opt -O2` | sqlite3 | 1.0023 | 1.0073 | 0.9998 |
| `buster-opt -O2` | shell | 1.0012 | 1.0050 | 0.9995 |

Head `28a15ad15ad8a1f848579af6ef7bb6d8057862a6`, base `c7289836d48750e1e4cf15cc974d41a0ed3988ac`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=c7289836d487 build/wf_bench --sweep build DIR INPUTS 28a15ad15ad8
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=c7289836d487 build/wf_bench --sweep build DIR INPUTS 28a15ad15ad8
```
