`buster-wf-opt -O2`, head `f6c5f805e` over its base `af6a0f9e9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5f2da5855f1bec4e`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0027 | 1.0023 | 0.9971 | 0.9970 | 0.9957 | 1.0041 | 1.0022 | 0.9985 | **1.0000** | 1.0041 | 1.0010 | 0.94% |
| shell | 1.0005 | 1.0032 | 0.9950 | 0.9994 | 0.9995 | 1.0005 | 0.9995 | 0.9981 | **0.9995** | 1.0032 | 1.0000 | 0.66% |

Within the 1% gate: the slowest placement reads 1.0041.
