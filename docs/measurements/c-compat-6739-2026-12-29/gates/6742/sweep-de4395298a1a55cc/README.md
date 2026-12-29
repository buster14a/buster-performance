# buster-opt qualification for #6784

`buster-opt -O2`, head `164e4e38a` over its base `5de6907c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `de4395298a1a55cc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9970 (15 rounds) | 0.9998 (17 rounds) | 1.0021 (15 rounds) | 1.0017 (15 rounds) | 1.0012 (15 rounds) | 0.9938 (15 rounds) | 0.9997 (15 rounds) | 0.9995 (15 rounds) | **0.9994** | 1.0021 | 1.0007 | 1.03% |
| shell | 0.9951 (15 rounds) | 0.9992 (15 rounds) | 1.0011 (15 rounds) | 0.9999 (15 rounds) | 1.0010 (15 rounds) | 0.9955 (15 rounds) | 1.0019 (15 rounds) | 0.9968 (15 rounds) | **0.9988** | 1.0019 | 0.9988 | 0.76% |

Within the 1% gate: the slowest placement reads 1.0021.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples
and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was
unset. No manual timing or trial comparison was used.

The request log reported no busy-process warning. The shared controller
does not snapshot /proc/loadavg. The machine and exact cell inputs are
recorded in the receipts.
