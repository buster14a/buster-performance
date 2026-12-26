`buster-wf-cc`, head `e0842f96a` over its base `ba27ff747` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `44cbf51c205fb6ad`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0020 | 1.0024 | 1.0040 | 1.0057 | 0.9943 | 0.9958 | 1.0018 | 1.0083 | **1.0018** | 1.0083 | 0.9982 | 1.42% |
| shell | 1.0056 | 0.9981 | 1.0015 | 0.9980 | 0.9990 | 1.0025 | 1.0018 | 1.0024 | **1.0011** | 1.0056 | 1.0033 | 1.28% |

Within the 1% gate: the slowest placement reads 1.0083.
