# Aligned parameters (#6624): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6973](https://github.com/buster14a/buster/pull/6973), issue #6624

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0007 | 1.0050 | 1.0003 |
| `buster-cc` | shell | 1.0006 | 1.0029 | 1.0010 |
| `buster-opt -O2` | sqlite3 | 1.0004 | 1.0067 | 1.0005 |
| `buster-opt -O2` | shell | 0.9994 | 1.0057 | 1.0001 |

Head `8837fbe5b5f395822b752bcd85c4788d1b99a7f9`, base `a5e5817d5ff2d76a9797c1b4e38c3a3ef91f8556`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=a5e5817d5ff2 build/wf_bench --sweep build DIR INPUTS 8837fbe5b5f3
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=a5e5817d5ff2 build/wf_bench --sweep build DIR INPUTS 8837fbe5b5f3
```
