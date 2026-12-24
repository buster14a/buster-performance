`buster-wf-opt -O2`, head `29660e4db` over its base `ee9bb872c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `4eeadf8431aff120`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0097 | 1.0021 | 0.9981 | 1.0051 | 1.0088 | 1.0038 | 1.0090 | 1.0095 | **1.0058** | 1.0097 | 1.0001 | 0.37% |
| shell | 1.0087 | 1.0001 | 1.0013 | 1.0020 | 1.0048 | 1.0023 | 1.0070 | 1.0053 | **1.0039** | 1.0087 | 0.9991 | 0.63% |

Within the 1% gate: the slowest placement reads 1.0097.
