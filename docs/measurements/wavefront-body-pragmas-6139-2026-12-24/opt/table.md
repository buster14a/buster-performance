`buster-wf-opt -O2`, head `2fe8bd1c6` over its base `9c22dcb85` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `632446c7882befdd`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0032 | 1.0049 | 1.0001 | 0.9989 | 1.0044 | 1.0040 | 0.9974 | 0.9984 | **1.0014** | 1.0049 | 0.9998 | 0.75% |
| shell | 0.9954 | 1.0037 | 0.9976 | 1.0050 | 1.0000 | 1.0009 | 0.9970 | 1.0005 | **1.0000** | 1.0050 | 1.0005 | 0.84% |

Within the 1% gate: the slowest placement reads 1.0050.
