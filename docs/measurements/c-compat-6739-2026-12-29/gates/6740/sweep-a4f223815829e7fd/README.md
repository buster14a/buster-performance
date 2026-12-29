# buster-cc qualification for #6776

`buster-cc`, head `5dbde77e6` over its base `5de6907c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a4f223815829e7fd`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0015 (19 rounds) | 0.9994 (19 rounds) | 0.9978 (15 rounds) | 1.0011 (15 rounds) | 0.9959 (15 rounds) | 1.0020 (17 rounds) | 1.0014 (15 rounds) | 0.9988 (15 rounds) | **0.9997** | 1.0020 | 1.0001 | 1.01% |
| shell | 1.0044 (21 rounds) | 0.9990 (19 rounds) | 1.0004 (17 rounds) | 1.0020 (17 rounds) | 1.0026 (17 rounds) | 0.9985 (17 rounds) | 0.9974 (17 rounds) | 0.9997 (17 rounds) | **1.0005** | 1.0044 | 1.0001 | 1.01% |
| lua33 | 1.0086 (first 1.0103) | 1.0001 (19 rounds) | 1.0064 (21 rounds) | 1.0028 (15 rounds) | 0.9984 (15 rounds) | 1.0001 (15 rounds) | 1.0051 (17 rounds) | 0.9997 (15 rounds) | **1.0027** | 1.0086 | 1.0010 | 0.69% |
| musl1336 | 1.0077 | 1.0029 (21 rounds) | 1.0042 (15 rounds) | 1.0020 (15 rounds) | 1.0069 (23 rounds) | 1.0008 (15 rounds) | 1.0013 (15 rounds) | 1.0057 (19 rounds) | **1.0039** | 1.0077 | 1.0011 | 0.57% |
| ctest220 | 1.0095 | 0.9997 (21 rounds) | 1.0077 | 1.0027 (17 rounds) | 1.0024 (19 rounds) | 1.0011 (19 rounds) | 1.0025 (19 rounds) | 1.0019 (19 rounds) | **1.0034** | 1.0095 | 1.0065 | 1.11% |
| raddbg | 1.0003 (19 rounds) | 0.9974 (17 rounds) | 1.0003 (19 rounds) | 1.0009 (15 rounds) | 0.9993 (15 rounds) | 1.0004 (15 rounds) | 1.0001 (15 rounds) | 0.9954 (17 rounds) | **0.9993** | 1.0009 | 1.0007 | 0.77% |
| radbin | 1.0000 (23 rounds) | 0.9991 (21 rounds) | 0.9980 (15 rounds) | 1.0044 (19 rounds) | 1.0000 (17 rounds) | 0.9980 (19 rounds) | 1.0001 (17 rounds) | 0.9990 (17 rounds) | **0.9998** | 1.0044 | 0.9999 | 0.86% |
| lnk | 1.0029 (19 rounds) | 0.9988 (15 rounds) | 1.0009 (15 rounds) | 0.9994 (17 rounds) | 1.0007 (17 rounds) | 0.9977 (17 rounds) | 1.0009 (17 rounds) | 0.9970 (15 rounds) | **0.9998** | 1.0029 | 0.9997 | 1.65% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| lua33 at p0 | 1.0086 | 0.9993 | 0.43% |

Within the 1% gate: the slowest placement reads 1.0095.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was unset.

The request log reported no busy-process warning. The shared controller does not snapshot /proc/loadavg. Machine and cell inputs are recorded in the receipts.
