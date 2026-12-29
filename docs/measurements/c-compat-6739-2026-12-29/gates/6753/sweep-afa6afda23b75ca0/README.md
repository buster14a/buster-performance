# buster-cc qualification for #6791

`buster-cc`, head `c97f249f3` over its base `e896d92e6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `afa6afda23b75ca0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9978 (15 rounds) | 0.9998 (15 rounds) | 0.9997 (15 rounds) | 0.9978 (17 rounds) | 1.0000 (17 rounds) | 0.9983 (15 rounds) | 0.9969 (15 rounds) | 1.0009 (15 rounds) | **0.9989** | 1.0009 | 0.9985 | 1.52% |
| shell | 1.0009 (17 rounds) | 0.9957 (17 rounds) | 1.0019 (17 rounds) | 0.9980 (17 rounds) | 1.0004 (17 rounds) | 0.9991 (17 rounds) | 0.9976 (17 rounds) | 0.9985 (17 rounds) | **0.9990** | 1.0019 | 1.0021 | 0.77% |
| lua33 | 0.9989 (15 rounds) | 0.9995 (17 rounds) | 1.0062 (21 rounds) | 0.9998 (15 rounds) | 0.9940 (17 rounds) | 0.9966 (15 rounds) | 1.0022 (17 rounds) | 1.0033 (17 rounds) | **1.0000** | 1.0062 | 0.9999 | 0.45% |
| musl1336 | 0.9971 (15 rounds) | 0.9963 (15 rounds) | 1.0047 (17 rounds) | 1.0026 (15 rounds) | 0.9954 (15 rounds) | 0.9971 (15 rounds) | 1.0036 (17 rounds) | 0.9964 (15 rounds) | **0.9992** | 1.0047 | 1.0017 | 1.16% |
| ctest220 | 1.0094 | 1.0019 (21 rounds) | 1.0035 (23 rounds) | 0.9940 (21 rounds) | 0.9968 (19 rounds) | 0.9970 (17 rounds) | 1.0027 (21 rounds) | 1.0006 (23 rounds) | **1.0007** | 1.0094 | 1.0046 | 1.33% |
| raddbg | 0.9973 (13 rounds) | 0.9970 (15 rounds) | 1.0016 (15 rounds) | 1.0018 (15 rounds) | 0.9993 (15 rounds) | 0.9978 (15 rounds) | 1.0005 (15 rounds) | 0.9979 (15 rounds) | **0.9992** | 1.0018 | 1.0001 | 1.09% |
| radbin | 1.0034 (17 rounds) | 1.0007 (15 rounds) | 1.0065 (23 rounds) | 1.0012 (17 rounds) | 1.0004 (15 rounds) | 0.9970 (17 rounds) | 1.0024 (23 rounds) | 1.0018 (15 rounds) | **1.0017** | 1.0065 | 0.9997 | 0.49% |
| lnk | 1.0051 (21 rounds) | 1.0000 (15 rounds) | 1.0030 (15 rounds) | 0.9999 (21 rounds) | 1.0032 (15 rounds) | 0.9993 (15 rounds) | 1.0030 (15 rounds) | 1.0018 (17 rounds) | **1.0019** | 1.0051 | 1.0009 | 1.25% |

Within the 1% gate: the slowest placement reads 1.0094.

[Report with full revisions and build hashes](speed.report) · [Manifest](manifest) ·
[Raw samples and receipts](raw) · [Placements](placements.txt) · [Holds](holds.txt) ·
[Machine](machine) · [Request](owner)

The official report returned 0 (passed). It checked the samples
and receipts from the normal shared 9700X queue. BUSTER_SWEEP_LOCK was
unset. No manual timing or trial comparison was used.

The request log reported no busy-process warning. The shared controller
does not snapshot /proc/loadavg. The machine and exact cell inputs are
recorded in the receipts.
