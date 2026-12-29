# Function sections, cleanup scopes, aligned locals (#5792 #5793 #6098): compile time

29 December 2026 · Ryzen 7 9700X · [PR #6965](https://github.com/buster14a/buster/pull/6965), issue #5792

**Within the 1% gate.** Times of the head over its base:

| Driver | Corpus | Mean of eight placements | Slowest placement | Main against itself |
| --- | --- | ---: | ---: | ---: |
| `buster-cc` | sqlite3 | 1.0009 | 1.0048 | 1.0017 |
| `buster-cc` | shell | 1.0015 | 1.0063 | 1.0030 |
| `buster-opt -O2` | sqlite3 | 0.9993 | 1.0045 | 1.0005 |
| `buster-opt -O2` | shell | 1.0016 | 1.0064 | 1.0000 |

Head `3c18035d069c09ad599d217c56e624450e12ae37`, base `0509b222d53cf64460585fcd27394be53a2db85a`. The directories under `sweep/` have each sweep's manifest with the hashes of the drivers
and the inputs, its raw samples, its log and `report.txt`, what `wf_bench --sweep report` said.

```sh
BUSTER_SWEEP_DRIVER=buster-cc BUSTER_SWEEP_BASE=0509b222d53c build/wf_bench --sweep build DIR INPUTS 3c18035d069c
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_BASE=0509b222d53c build/wf_bench --sweep build DIR INPUTS 3c18035d069c
```
