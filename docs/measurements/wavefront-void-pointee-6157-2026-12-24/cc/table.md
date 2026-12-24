`buster-wf-cc`, head `9153674b1` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0f9e7c291ca7fa30`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0029 | 1.0037 | 1.0013 | 0.9963 | 0.9979 | 1.0038 | 0.9996 | 0.9977 | **1.0004** | 1.0038 | 1.0006 | 0.33% |
| shell | 1.0023 | 1.0004 | 1.0013 | 0.9979 | 0.9970 | 1.0043 | 0.9988 | 1.0010 | **1.0004** | 1.0043 | 1.0024 | 1.07% |

Within the 1% gate: the slowest placement reads 1.0043.
