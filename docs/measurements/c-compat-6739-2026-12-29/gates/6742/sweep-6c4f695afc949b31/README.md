# buster-cc qualification for #6784

`buster-cc`, head `7655c9856` over its base `5de6907c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `6c4f695afc949b31`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0035 (19 rounds) | 0.9994 (15 rounds) | 1.0007 (15 rounds) | 1.0048 (17 rounds) | 0.9957 (17 rounds) | 1.0022 (15 rounds) | 1.0009 (15 rounds) | 1.0007 (15 rounds) | **1.0010** | 1.0048 | 0.9993 | 1.00% |
| shell | 0.9998 (17 rounds) | 1.0027 (17 rounds) | 1.0047 (19 rounds) | 1.0005 (17 rounds) | 0.9992 (19 rounds) | 0.9982 (17 rounds) | 0.9974 (17 rounds) | 0.9998 (15 rounds) | **1.0003** | 1.0047 | 1.0016 | 0.79% |
| lua33 | 1.0076 | 0.9980 (15 rounds) | 0.9999 (15 rounds) | 1.0043 (17 rounds) | 1.0014 (17 rounds) | 0.9972 (15 rounds) | 1.0005 (15 rounds) | 1.0017 (17 rounds) | **1.0013** | 1.0076 | 1.0011 | 0.94% |
| musl1336 | 1.0022 (19 rounds) | 1.0031 (17 rounds) | 0.9996 (15 rounds) | 0.9953 (21 rounds) | 0.9981 (15 rounds) | 1.0031 (17 rounds) | 0.9962 (15 rounds) | 1.0015 (15 rounds) | **0.9999** | 1.0031 | 1.0007 | 0.63% |
| ctest220 | 1.0022 (21 rounds) | 1.0004 (19 rounds) | 0.9993 | 0.9995 (19 rounds) | 0.9975 (17 rounds) | 0.9986 | 0.9975 (21 rounds) | 1.0099 | **1.0006** | 1.0099 | 1.0062 | 1.18% |
| raddbg | 0.9959 (15 rounds) | 0.9985 (15 rounds) | 1.0013 (15 rounds) | 1.0020 (15 rounds) | 0.9980 (15 rounds) | 1.0000 (15 rounds) | 0.9997 (15 rounds) | 0.9957 (17 rounds) | **0.9989** | 1.0020 | 0.9987 | 1.53% |
| radbin | 1.0027 (17 rounds) | 0.9996 (15 rounds) | 0.9976 (15 rounds) | 0.9948 (19 rounds) | 0.9964 (15 rounds) | 0.9995 (17 rounds) | 0.9992 (15 rounds) | 0.9976 (17 rounds) | **0.9984** | 1.0027 | 1.0017 | 2.16% |
| lnk | 1.0006 (17 rounds) | 0.9981 (17 rounds) | 0.9998 (15 rounds) | 1.0027 (17 rounds) | 1.0003 (15 rounds) | 0.9932 (15 rounds) | 1.0004 (15 rounds) | 0.9977 (15 rounds) | **0.9991** | 1.0027 | 0.9995 | 1.86% |

Within the 1% gate: the slowest placement reads 1.0099.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was unset.

The request log reported no busy-process warning. The shared controller does not snapshot /proc/loadavg. Machine and cell inputs are recorded in the receipts.
