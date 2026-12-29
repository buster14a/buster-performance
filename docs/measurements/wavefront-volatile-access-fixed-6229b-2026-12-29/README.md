# Volatile accesses, fixed head (#6229): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6940](https://github.com/buster14a/buster/pull/6940), issue #6229. `buster-opt` alone, with the fix `b1d663e1a`; the first timing is in `wavefront-volatile-access-6229-2026-12-29`.

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-opt -O2` | sqlite3 | 1.0019 | 1.0080 | 1.0019 |
| `buster-opt -O2` | shell | 1.0027 | 1.0054 | 1.0002 |

Head `b1d663e1a43c695d19d51bee24fd26a3bb72c6be`, base `2f3b487aa431bf98a4dca91527e5fc778ee83ccf`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=2f3b487aa431 build/wf_bench --sweep build DIR INPUTS b1d663e1a43c
```
