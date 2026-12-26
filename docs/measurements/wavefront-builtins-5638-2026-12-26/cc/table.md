`buster-wf-cc`, head `f298b6fef` over its base `64f3782a4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `0a4853e49bec8151`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0099 | 1.0016 | 1.0055 | 1.0013 | 0.9846 | 0.9969 | 1.0012 | 1.0026 | **1.0004** | 1.0099 | 1.0027 | 4.51% |
| shell | 1.0036 | 0.9966 | 1.0038 | 1.0012 | 0.9957 | 0.9999 | 1.0007 | 1.0026 | **1.0005** | 1.0038 | 1.0019 | 1.04% |

Within the 1% gate: the slowest placement reads 1.0099.
