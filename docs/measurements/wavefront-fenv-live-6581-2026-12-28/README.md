# Floating-point operations that stay under FENV_ACCESS: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6790](https://github.com/buster14a/buster/pull/6790), issue #6581

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0008 | 1.0029 | 0.9995 |
| `buster-opt -O2` | shell | 1.0023 | 1.0064 | 1.0006 |

Head `b799983322a3dbb353710dbd80897846f7b790ba`, base `c7289836d48750e1e4cf15cc974d41a0ed3988ac`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=c7289836d487 build/wf_bench --sweep build DIR INPUTS b799983322a3
```
