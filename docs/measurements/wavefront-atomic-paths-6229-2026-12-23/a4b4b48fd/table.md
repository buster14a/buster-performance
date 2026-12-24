`buster-wf-opt -O2`, head `83175b6ee` over its base `a4b4b48fd` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `95298b401bac55e4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0041 | 1.0018 | 1.0006 | 0.9978 | 1.0007 | 0.9979 | 0.9976 | 0.9978 | **0.9998** | 1.0041 | 1.0006 | 0.84% |
| shell | 1.0024 | 1.0006 | 0.9980 | 0.9970 | 0.9977 | 1.0031 | 1.0005 | 1.0009 | **1.0000** | 1.0031 | 0.9997 | 0.43% |
| lnk | 1.0019 | 1.0010 | 0.9969 | 0.9975 | 0.9990 | 1.0032 | 0.9997 | 1.0005 | **0.9999** | 1.0032 | 0.9992 | 0.59% |

Within the 1% gate: the slowest placement reads 1.0041.
