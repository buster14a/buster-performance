`buster-wf-cc`, head `dba9f893e` over its base `f7c7ae062` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9101a3cb160e143c`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0039 (17 rounds) | 0.9990 (17 rounds) | 0.9993 (17 rounds) | 0.9998 (19 rounds) | 0.9998 (17 rounds) | 1.0026 (15 rounds) | 0.9992 (15 rounds) | 1.0041 (19 rounds) | **1.0010** | 1.0041 | 1.0003 | 0.64% |
| shell | 1.0000 (15 rounds) | 1.0004 (17 rounds) | 1.0035 (17 rounds) | 1.0032 (17 rounds) | 1.0006 (17 rounds) | 1.0008 (17 rounds) | 0.9988 (17 rounds) | 1.0039 (19 rounds) | **1.0014** | 1.0039 | 1.0012 | 0.64% |
| lua33 | 1.0036 (17 rounds) | 0.9989 (15 rounds) | 0.9978 (17 rounds) | 1.0017 (17 rounds) | 0.9998 (17 rounds) | 0.9965 (15 rounds) | 0.9940 (15 rounds) | 1.0045 (19 rounds) | **0.9996** | 1.0045 | 1.0002 | 1.43% |
| musl1336 | 0.9985 (19 rounds) | 1.0007 (17 rounds) | 0.9986 (19 rounds) | 1.0009 (19 rounds) | 1.0006 (15 rounds) | 0.9999 (15 rounds) | 0.9937 (19 rounds) | 0.9996 (17 rounds) | **0.9991** | 1.0009 | 1.0008 | 0.57% |
| ctest220 | 1.0031 (23 rounds) | 0.9992 (19 rounds) | 1.0015 (19 rounds) | 0.9996 (19 rounds) | 1.0018 (21 rounds) | 0.9970 (21 rounds) | 0.9990 (21 rounds) | 1.0039 (21 rounds) | **1.0006** | 1.0039 | 1.0008 | 1.25% |

Within the 1% gate: the slowest placement reads 1.0045.
