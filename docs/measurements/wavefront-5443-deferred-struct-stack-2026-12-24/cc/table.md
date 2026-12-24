`buster-wf-cc`, head `3e5e229b5` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `558e3c2f02679c85`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0008 | 1.0031 | 1.0031 | 0.9979 | 1.0012 | 0.9993 | 1.0011 | 1.0059 | **1.0015** | 1.0059 | 0.9996 | 0.43% |
| shell | 1.0015 | 0.9955 | 0.9968 | 0.9990 | 1.0008 | 1.0004 | 1.0015 | 1.0043 | **1.0000** | 1.0043 | 1.0014 | 1.70% |

Within the 1% gate: the slowest placement reads 1.0059.
