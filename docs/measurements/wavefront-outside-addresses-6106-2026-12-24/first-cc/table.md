`buster-wf-cc`, head `5f9c703b7` over its base `ce8d26ea8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a9de58df6f3174cc`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9993 | 0.9990 | 0.9992 | 1.0005 | 1.0015 | 1.0000 | 1.0008 | 0.9989 | **0.9999** | 1.0015 | 1.0013 | 0.82% |
| shell | 0.9941 | 1.0024 | 0.9988 | 1.0030 | 1.0020 | 1.0013 | 0.9997 | 1.0024 | **1.0005** | 1.0030 | 1.0005 | 2.78% |

Within the 1% gate: the slowest placement reads 1.0030.
