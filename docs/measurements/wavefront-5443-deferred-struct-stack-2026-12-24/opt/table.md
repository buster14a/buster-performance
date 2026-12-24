`buster-wf-opt -O2`, head `afabf60ea` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `afeb9817f710cf0b`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9988 | 0.9974 | 0.9995 | 0.9987 | 0.9985 | 0.9956 | 0.9979 | 0.9993 | **0.9982** | 0.9995 | 1.0002 | 0.75% |
| shell | 1.0001 | 0.9973 | 0.9987 | 0.9991 | 0.9965 | 0.9982 | 1.0009 | 1.0012 | **0.9990** | 1.0012 | 1.0007 | 0.48% |

Within the 1% gate: the slowest placement reads 1.0012.
