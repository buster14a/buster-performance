# Invalid macro definitions: compile time

28 December 2026 · Ryzen 7 9700X · [PR #6795](https://github.com/buster14a/buster/pull/6795), issue #6618

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0003 | 1.0036 | 1.0014 |
| `buster-cc` | shell | 1.0016 | 1.0047 | 1.0002 |
| `buster-opt -O2` | sqlite3 | 1.0021 | 1.0058 | 1.0010 |
| `buster-opt -O2` | shell | 1.0023 | 1.0068 | 0.9998 |

Head `3220d78e03d20941374d65bfacfec70958d07d73`, base `46d2a75afa9e34e0e8cd4d44b35216cb227f7e3c`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=46d2a75afa9e build/wf_bench --sweep build DIR INPUTS 3220d78e03d2
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=46d2a75afa9e build/wf_bench --sweep build DIR INPUTS 3220d78e03d2
```
