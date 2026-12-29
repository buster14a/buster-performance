# buster-opt qualification for #6784

`buster-opt -O2`, head `7655c9856` over its base `5de6907c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `2144bd622234c1ae`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9971 (17 rounds) | 1.0049 (19 rounds) | 1.0044 (19 rounds) | 1.0030 (19 rounds) | 1.0011 (17 rounds) | 0.9950 (15 rounds) | 0.9982 (19 rounds) | 1.0028 (19 rounds) | **1.0008** | 1.0049 | 1.0005 | 0.54% |
| shell | 0.9940 (17 rounds) | 0.9975 (17 rounds) | 0.9954 (17 rounds) | 1.0022 (17 rounds) | 1.0023 (17 rounds) | 0.9957 (15 rounds) | 0.9957 (21 rounds) | 0.9973 (19 rounds) | **0.9975** | 1.0023 | 1.0011 | 1.56% |

Within the 1% gate: the slowest placement reads 1.0049.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was unset.

The request log reported no busy-process warning. The shared controller does not snapshot /proc/loadavg. Machine and cell inputs are recorded in the receipts.
