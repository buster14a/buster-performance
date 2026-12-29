# buster-opt qualification for #6794

`buster-opt -O2`, head `489b8a128` over its base `c7289836d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9f17db23034a4c99`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9998 (15 rounds) | 0.9957 | 0.9990 (15 rounds) | 1.0007 (15 rounds) | 0.9998 (15 rounds) | 1.0003 (15 rounds) | 0.9990 (15 rounds) | 1.0013 (15 rounds) | **0.9995** | 1.0013 | 1.0013 | 0.78% |
| shell | 1.0000 (17 rounds) | 0.9975 (17 rounds) | 0.9984 (15 rounds) | 1.0004 (17 rounds) | 0.9980 (15 rounds) | 0.9996 (15 rounds) | 1.0024 (15 rounds) | 1.0042 (17 rounds) | **1.0000** | 1.0042 | 1.0010 | 0.72% |

Within the 1% gate: the slowest placement reads 1.0042.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was unset.

The request log reported no busy-process warning. The shared controller does not snapshot /proc/loadavg. Machine and cell inputs are recorded in the receipts.
