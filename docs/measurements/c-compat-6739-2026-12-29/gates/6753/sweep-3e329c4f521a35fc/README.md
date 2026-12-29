# buster-opt qualification for #6791

`buster-opt -O2`, head `c97f249f3` over its base `e896d92e6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3e329c4f521a35fc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9960 (15 rounds) | 0.9991 (15 rounds) | 0.9978 (15 rounds) | 1.0045 (19 rounds) | 0.9995 (17 rounds) | 0.9977 (19 rounds) | 1.0046 (17 rounds) | 1.0028 (15 rounds) | **1.0003** | 1.0046 | 1.0000 | 0.82% |
| shell | 0.9977 (15 rounds) | 1.0002 (15 rounds) | 1.0025 (17 rounds) | 1.0068 | 1.0064 | 0.9992 (23 rounds) | 1.0023 (15 rounds) | 1.0047 (19 rounds) | **1.0025** | 1.0068 | 0.9999 | 1.06% |

Within the 1% gate: the slowest placement reads 1.0068.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples
and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was
unset. No manual timing or trial comparison was used.

Neither of the two requests serving these holds logged a busy-process
warning. The official command recorded elapsed hold time. Its retrieved
results contain no separate per-hold load-average snapshots.
