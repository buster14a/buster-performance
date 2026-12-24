`buster-wf-opt -O2`, head `e97ca3b02` over its base `c6f32de76` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `dd4b43b663d647cc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9978 | 1.0000 | 1.0017 | 1.0008 | 1.0016 | 1.0026 | 0.9999 | 0.9994 | **1.0005** | 1.0026 | 0.9996 | 0.70% |
| shell | 0.9955 | 0.9989 | 0.9995 | 1.0001 | 0.9997 | 0.9992 | 0.9992 | 0.9994 | **0.9989** | 1.0001 | 0.9999 | 0.54% |

Within the 1% gate: the slowest placement reads 1.0026.
