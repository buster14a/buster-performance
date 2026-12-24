`buster-wf-opt -O2`, head `959cf18ed` over its base `b240baccc` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `df0b52fa53e571ab`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9997 | 0.9983 | 0.9980 | 0.9954 | 0.9946 | 1.0001 | 0.9992 | 0.9992 | **0.9981** | 1.0001 | 0.9990 | 0.65% |
| shell | 1.0015 | 1.0003 | 0.9999 | 0.9954 | 0.9979 | 0.9999 | 1.0021 | 0.9986 | **0.9994** | 1.0021 | 0.9998 | 0.67% |

Within the 1% gate: the slowest placement reads 1.0021.
