`buster-wf-opt -O2`, head `503a69b8c` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3d071d6a735f014b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9962 | 0.9976 | 1.0030 | 1.0000 | 0.9951 | 0.9926 | 0.9987 | 0.9991 | **0.9978** | 1.0030 | 1.0001 | 0.47% |
| shell | 1.0013 | 0.9977 | 1.0009 | 1.0013 | 0.9992 | 0.9966 | 0.9942 | 1.0014 | **0.9991** | 1.0014 | 1.0003 | 0.72% |

Within the 1% gate: the slowest placement reads 1.0030.
