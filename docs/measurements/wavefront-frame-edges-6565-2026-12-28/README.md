# The edges of the optimizing path's frame (#6565, #6566)

28 December 2026, Ryzen 7 9700X, [PR #6617](https://github.com/buster14a/buster/pull/6617). The check that keeps a frame displacement within 32 bits costs nothing measurable. `buster-cc` is byte for byte the same as the base's, so only `buster-opt` was timed.

`buster-opt -O2`, head `0efcad190` over its base `bf6e5c289` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4b3ddad915e146b8`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9981 (15 rounds) | 1.0009 (15 rounds) | 1.0023 (15 rounds) | 0.9977 (17 rounds) | 1.0007 (15 rounds) | 1.0021 (17 rounds) | 1.0010 (15 rounds) | 1.0001 (19 rounds) | **1.0004** | 1.0023 | 0.9992 | 0.70% |
| shell | 0.9997 (17 rounds) | 1.0007 (15 rounds) | 0.9987 (15 rounds) | 0.9994 (19 rounds) | 0.9962 (17 rounds) | 1.0048 (19 rounds) | 0.9994 (15 rounds) | 0.9991 (21 rounds) | **0.9997** | 1.0048 | 0.9998 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0048.

`wf_gates` found the corpora's objects the same as the base's, byte for byte: 1,839 at `-O0` and 1,839 at `-O2`.

`raw/` has the samples, `manifest` the hashes of what was compared, and `report.txt` the full report.
