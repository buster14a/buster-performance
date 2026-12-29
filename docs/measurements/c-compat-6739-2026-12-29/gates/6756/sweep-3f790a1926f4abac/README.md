# buster-cc qualification for #6789

`buster-cc`, head `a975291aa` over its base `c7289836d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3f790a1926f4abac`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0025 (17 rounds) | 0.9997 (17 rounds) | 0.9986 (15 rounds) | 1.0037 (17 rounds) | 0.9976 (15 rounds) | 0.9983 (15 rounds) | 0.9991 (15 rounds) | 1.0005 (15 rounds) | **1.0000** | 1.0037 | 0.9995 | 0.77% |
| shell | 1.0043 (19 rounds) | 0.9967 (17 rounds) | 0.9995 (17 rounds) | 0.9990 (17 rounds) | 1.0014 (17 rounds) | 1.0002 (17 rounds) | 0.9968 (17 rounds) | 0.9972 (17 rounds) | **0.9994** | 1.0043 | 1.0007 | 1.05% |
| lua33 | 1.0018 (17 rounds) | 0.9964 (15 rounds) | 1.0022 (15 rounds) | 0.9991 (15 rounds) | 0.9966 (15 rounds) | 0.9992 (17 rounds) | 1.0009 (15 rounds) | 1.0004 (17 rounds) | **0.9996** | 1.0022 | 1.0012 | 1.46% |
| musl1336 | 1.0047 (21 rounds) | 0.9971 (15 rounds) | 1.0046 (17 rounds) | 1.0008 (21 rounds) | 0.9989 (15 rounds) | 0.9960 (17 rounds) | 1.0038 (17 rounds) | 1.0003 (17 rounds) | **1.0008** | 1.0047 | 0.9998 | 0.91% |
| ctest220 | 1.0011 (19 rounds) | 0.9974 (19 rounds) | 1.0019 (19 rounds) | 1.0083 | 1.0007 (15 rounds) | 0.9983 (21 rounds) | 1.0065 | 1.0014 (17 rounds) | **1.0019** | 1.0083 | 1.0030 | 0.85% |
| raddbg | 1.0041 (19 rounds) | 0.9995 (15 rounds) | 0.9983 (15 rounds) | 0.9987 (15 rounds) | 1.0004 (15 rounds) | 0.9980 (15 rounds) | 0.9970 (15 rounds) | 1.0027 (15 rounds) | **0.9998** | 1.0041 | 0.9994 | 0.95% |
| radbin | 0.9995 (19 rounds) | 0.9995 (17 rounds) | 0.9977 (21 rounds) | 1.0010 (17 rounds) | 0.9985 (15 rounds) | 0.9995 (15 rounds) | 0.9999 (21 rounds) | 0.9980 (19 rounds) | **0.9992** | 1.0010 | 0.9996 | 0.74% |
| lnk | 0.9990 (19 rounds) | 0.9989 (15 rounds) | 0.9994 (19 rounds) | 1.0002 (17 rounds) | 0.9929 (17 rounds) | 1.0009 (15 rounds) | 0.9998 (15 rounds) | 1.0036 (17 rounds) | **0.9993** | 1.0036 | 1.0004 | 2.15% |

Within the 1% gate: the slowest placement reads 1.0083.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples
and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was
unset. No manual timing or trial comparison was used.

The request log reported no busy-process warning. The shared controller
does not snapshot /proc/loadavg. The machine and exact cell inputs are
recorded in the receipts.
