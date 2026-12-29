# Aligned parameters (#6624): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6973](https://github.com/buster14a/buster/pull/6973), issue #6624

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9997 | 1.0041 | 1.0008 |
| `buster-cc` | shell | 1.0012 | 1.0081 | 1.0027 |
| `buster-opt -O2` | sqlite3 | 1.0008 | 1.0052 | 0.9999 |
| `buster-opt -O2` | shell | 1.0000 | 1.0017 | 0.9999 |

Head `511491e0b0a4a06427444a5feaa8abaaa2f1b9d4`, base `8ecc33ec87ccd438a74cfa457936697583aff1fe`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=8ecc33ec87cc build/wf_bench --sweep build DIR INPUTS 511491e0b0a4
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=8ecc33ec87cc build/wf_bench --sweep build DIR INPUTS 511491e0b0a4
```

`first/` has the comparison of `8837fbe5b` with `a5e5817d5`, before main got #6972 and #6975: slowest placement 1.0050 in
`buster-cc` and 1.0067 in `buster-opt -O2`.
