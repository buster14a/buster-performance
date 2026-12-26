`buster-wf-opt -O2`, head `e68b32e00` over its base `c0037a7d6` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `223bb2611cddab0a`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9991 | 0.9984 | 0.9948 | 1.0037 | 1.0025 | 1.0036 | 0.9989 | 1.0000 | **1.0001** | 1.0037 | 1.0000 | 0.80% |
| shell | 1.0033 | 1.0007 | 0.9929 | 1.0001 | 1.0010 | 1.0055 | 0.9989 | 1.0035 | **1.0007** | 1.0055 | 1.0005 | 1.02% |

Within the 1% gate: the slowest placement reads 1.0055.
