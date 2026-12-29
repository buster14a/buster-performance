# Wrapped calls of always_inline functions (#6151): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6950](https://github.com/buster14a/buster/pull/6950), issue #6151

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 0.9997 | 1.0035 | 0.9981 |
| `buster-cc` | shell | 0.9997 | 1.0039 | 1.0013 |
| `buster-opt -O2` | sqlite3 | 0.9970 | 1.0026 | 0.9997 |
| `buster-opt -O2` | shell | 0.9991 | 1.0072 | 1.0004 |

Head `b6351d2f07d04c3edaac0131d00041b640832831`, base `0509b222d53cf64460585fcd27394be53a2db85a`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=0509b222d53c build/wf_bench --sweep build DIR INPUTS b6351d2f07d0
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=0509b222d53c build/wf_bench --sweep build DIR INPUTS b6351d2f07d0
```

`first-head-85dab8018` has the reports and samples of the first version, whose `buster-opt` was over the gate: 1.0150 on SQLite and 1.0112 on the shell at the slowest placement. It was changed after that, and the table above is the second version's.
