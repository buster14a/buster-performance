`buster-wf-cc`, head `959cf18ed` over its base `b240baccc` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `ff8ca4d0475c25a5`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0023 | 1.0015 | 0.9986 | 0.9998 | 0.9988 | 0.9997 | 1.0003 | 0.9983 | **0.9999** | 1.0023 | 0.9991 | 1.15% |
| shell | 1.0003 | 1.0021 | 1.0018 | 1.0018 | 1.0017 | 1.0030 | 1.0065 | 0.9996 | **1.0021** | 1.0065 | 1.0006 | 0.90% |

Within the 1% gate: the slowest placement reads 1.0065.
