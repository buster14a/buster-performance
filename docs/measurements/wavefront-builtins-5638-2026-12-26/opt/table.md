`buster-wf-opt -O2`, head `5ceedac41` over its base `64f3782a4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9b952f1e3dc867b5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9996 | 1.0002 | 1.0024 | 0.9973 | 0.9971 | 0.9986 | 0.9998 | 1.0005 | **0.9994** | 1.0024 | 0.9996 | 0.74% |
| shell | 1.0012 | 0.9976 | 1.0039 | 0.9991 | 0.9957 | 1.0005 | 1.0032 | 1.0012 | **1.0003** | 1.0039 | 1.0012 | 1.13% |

Within the 1% gate: the slowest placement reads 1.0039.
