`buster-wf-opt -O2`, head `d99868237` over its base `ce8d26ea8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `701845a143e0fc15`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0012 | 1.0028 | 1.0028 | 1.0001 | 1.0063 | 1.0045 | 0.9953 | 0.9987 | **1.0015** | 1.0063 | 1.0002 | 0.54% |
| shell | 0.9975 | 1.0085 | 0.9961 | 1.0022 | 0.9997 | 1.0006 | 0.9981 | 1.0018 | **1.0006** | 1.0085 | 1.0002 | 0.68% |

Within the 1% gate: the slowest placement reads 1.0085.
