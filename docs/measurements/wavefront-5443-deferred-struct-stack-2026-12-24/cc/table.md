`buster-wf-cc`, head `afabf60ea` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4b02a0e705f562ad`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0008 | 1.0010 | 0.9997 | 1.0003 | 1.0037 | 0.9994 | 1.0018 | 1.0064 | **1.0016** | 1.0064 | 1.0001 | 0.49% |
| shell | 1.0013 | 0.9977 | 1.0003 | 0.9991 | 1.0031 | 0.9931 | 0.9976 | 0.9996 | **0.9990** | 1.0031 | 0.9990 | 3.37% |

Within the 1% gate: the slowest placement reads 1.0064.
