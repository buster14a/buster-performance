`buster-wf-cc`, head `f6c5f805e` over its base `af6a0f9e9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `a5a1f2e83f1465c2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9995 | 1.0000 | 1.0010 | 0.9997 | 1.0048 | 1.0022 | 0.9981 | 1.0034 | **1.0011** | 1.0048 | 1.0018 | 2.08% |
| shell | 0.9970 | 1.0011 | 1.0067 | 1.0030 | 1.0072 | 1.0064 | 1.0014 | 1.0032 | **1.0033** | 1.0072 | 1.0028 | 0.73% |

Within the 1% gate: the slowest placement reads 1.0072.
