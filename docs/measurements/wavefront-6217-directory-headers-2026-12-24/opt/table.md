`buster-wf-opt -O2`, head `79e235031` over its base `c43eb09ba` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `c60ffad6f8176cec`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9949 | 1.0012 | 0.9993 | 0.9969 | 0.9979 | 1.0005 | 1.0023 | 0.9989 | **0.9990** | 1.0023 | 0.9992 | 1.09% |
| shell | 1.0029 | 0.9999 | 0.9997 | 1.0000 | 0.9984 | 0.9987 | 1.0032 | 1.0005 | **1.0004** | 1.0032 | 0.9994 | 0.60% |

Within the 1% gate: the slowest placement reads 1.0032.
