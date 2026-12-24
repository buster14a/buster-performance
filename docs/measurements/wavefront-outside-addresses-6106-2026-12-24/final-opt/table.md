`buster-wf-opt -O2`, head `a96425c4c` over its base `6453e1db8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ff177c0e0eef58d4`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0034 | 1.0083 | 1.0012 | 1.0042 | 1.0032 | 1.0066 | 0.9988 | 1.0049 | **1.0038** | 1.0083 | 1.0002 | 0.69% |
| shell | 1.0020 | 1.0031 | 1.0024 | 1.0012 | 0.9960 | 1.0026 | 0.9984 | 1.0007 | **1.0008** | 1.0031 | 0.9996 | 0.94% |

Within the 1% gate: the slowest placement reads 1.0083.
