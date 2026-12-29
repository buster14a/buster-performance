# buster-cc qualification for #6816

`buster-cc`, head `eacabcdf0` over its base `0b0fe7045` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8e83c5b4838a3162`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9918 (15 rounds) | 1.0053 (21 rounds) | 0.9990 (15 rounds) | 0.9997 (15 rounds) | 0.9985 (15 rounds) | 0.9997 (15 rounds) | 1.0003 (15 rounds) | 0.9999 (15 rounds) | **0.9993** | 1.0053 | 0.9983 | 2.77% |
| shell | 0.9991 (17 rounds) | 1.0057 (19 rounds) | 0.9992 (17 rounds) | 0.9991 (17 rounds) | 1.0002 (17 rounds) | 0.9961 (15 rounds) | 0.9974 (17 rounds) | 1.0002 (17 rounds) | **0.9996** | 1.0057 | 1.0005 | 1.00% |

Within the 1% gate: the slowest placement reads 1.0057.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was unset.

The request log reported no busy-process warning. The shared controller does not snapshot /proc/loadavg. Machine and cell inputs are recorded in the receipts.
