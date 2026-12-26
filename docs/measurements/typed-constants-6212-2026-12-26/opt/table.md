`buster-wf-opt -O2`, head `dba9f893e` over its base `f7c7ae062` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `b8cb3cf62b4bd311`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9974 (21 rounds) | 0.9981 (19 rounds) | 1.0018 (19 rounds) | 1.0002 (17 rounds) | 0.9974 (15 rounds) | 1.0007 (15 rounds) | 1.0000 (17 rounds) | 1.0056 (23 rounds) | **1.0001** | 1.0056 | 0.9994 | 1.14% |
| shell | 0.9996 (19 rounds) | 0.9990 (21 rounds) | 1.0008 (19 rounds) | 1.0005 (21 rounds) | 0.9977 (17 rounds) | 0.9997 (19 rounds) | 0.9973 (21 rounds) | 1.0047 (21 rounds) | **0.9999** | 1.0047 | 0.9992 | 1.06% |
| lua33 | 0.9972 (15 rounds) | 1.0022 (19 rounds) | 1.0031 (17 rounds) | 1.0011 (17 rounds) | 0.9988 (17 rounds) | 0.9998 (17 rounds) | 1.0000 (17 rounds) | 1.0012 (19 rounds) | **1.0004** | 1.0031 | 0.9991 | 0.88% |

Within the 1% gate: the slowest placement reads 1.0056.
