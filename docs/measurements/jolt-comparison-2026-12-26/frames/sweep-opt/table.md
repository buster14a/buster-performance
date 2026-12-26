`buster-wf-opt -O2`, head `806b49d3e` over its base `05bdbfe16` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `9c7b6e4730609bd2`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9984 (15 rounds) | 0.9972 (13 rounds) | 1.0024 (15 rounds) | 0.9998 (15 rounds) | 0.9982 (17 rounds) | 1.0008 (15 rounds) | 1.0007 (15 rounds) | 1.0015 (15 rounds) | **0.9998** | 1.0024 | 0.9994 | 0.41% |
| shell | 1.0006 (15 rounds) | 1.0022 (15 rounds) | 1.0013 (15 rounds) | 1.0010 (15 rounds) | 0.9992 (15 rounds) | 0.9994 (15 rounds) | 0.9981 (15 rounds) | 1.0061 (21 rounds) | **1.0010** | 1.0061 | 1.0012 | 0.66% |

Within the 1% gate: the slowest placement reads 1.0061.
