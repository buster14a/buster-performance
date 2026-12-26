`buster-wf-cc`, head `806b49d3e` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e18bb3d16cf16808`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0012 (15 rounds) | 0.9995 (15 rounds) | 1.0000 (15 rounds) | 0.9993 (17 rounds) | 0.9983 (15 rounds) | 1.0003 (15 rounds) | 0.9982 (15 rounds) | 1.0003 (15 rounds) | **0.9996** | 1.0012 | 1.0018 | 1.48% |
| shell | 1.0020 (17 rounds) | 0.9991 (17 rounds) | 1.0007 (15 rounds) | 0.9999 (17 rounds) | 1.0008 (17 rounds) | 1.0039 (17 rounds) | 0.9988 (17 rounds) | 1.0047 (19 rounds) | **1.0012** | 1.0047 | 0.9999 | 0.52% |
| lua33 | 0.9989 (15 rounds) | 1.0008 (15 rounds) | 0.9993 (17 rounds) | 1.0006 (15 rounds) | 0.9997 (15 rounds) | 1.0014 (15 rounds) | 1.0002 (15 rounds) | 1.0003 (15 rounds) | **1.0001** | 1.0014 | 1.0002 | 0.93% |
| musl1336 | 1.0007 (15 rounds) | 0.9985 (15 rounds) | 0.9986 (15 rounds) | 0.9979 (15 rounds) | 1.0009 (15 rounds) | 0.9977 (15 rounds) | 0.9980 (15 rounds) | 0.9982 (15 rounds) | **0.9988** | 1.0009 | 1.0001 | 0.72% |
| ctest220 | 0.9990 (19 rounds) | 1.0025 (19 rounds) | 1.0006 (17 rounds) | 1.0013 (19 rounds) | 1.0008 (19 rounds) | 1.0018 (19 rounds) | 1.0015 (19 rounds) | 1.0005 (19 rounds) | **1.0010** | 1.0025 | 1.0002 | 0.76% |
| raddbg | 0.9987 (15 rounds) | 1.0008 (17 rounds) | 1.0033 (15 rounds) | 1.0026 (15 rounds) | 0.9967 (17 rounds) | 0.9997 (15 rounds) | 1.0019 (15 rounds) | 0.9995 (15 rounds) | **1.0004** | 1.0033 | 0.9999 | 1.11% |
| radbin | 0.9986 (21 rounds) | 1.0017 (21 rounds) | 1.0010 (21 rounds) | 1.0007 (21 rounds) | 1.0006 (21 rounds) | 0.9994 (21 rounds) | 1.0034 (21 rounds) | 1.0003 (19 rounds) | **1.0007** | 1.0034 | 1.0018 | 1.05% |
| lnk | 0.9943 (19 rounds) | 0.9978 (19 rounds) | 1.0004 (21 rounds) | 0.9988 (21 rounds) | 0.9967 (21 rounds) | 0.9998 (21 rounds) | 1.0009 (19 rounds) | 1.0001 (21 rounds) | **0.9986** | 1.0009 | 0.9995 | 2.22% |

Within the 1% gate: the slowest placement reads 1.0047.
