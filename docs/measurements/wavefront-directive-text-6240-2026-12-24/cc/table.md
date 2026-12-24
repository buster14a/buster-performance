`buster-wf-cc`, head `ecf0a1e11` over its base `c43eb09ba` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `8e2351951c04b3f0`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0019 | 0.9994 | 0.9995 | 1.0015 | 0.9955 | 0.9976 | 0.9981 | 0.9985 | **0.9990** | 1.0019 | 1.0016 | 2.06% |
| shell | 1.0017 | 0.9992 | 0.9996 | 0.9926 | 1.0040 | 0.9975 | 1.0023 | 0.9988 | **0.9995** | 1.0040 | 1.0030 | 3.70% |

Within the 1% gate: the slowest placement reads 1.0040.
