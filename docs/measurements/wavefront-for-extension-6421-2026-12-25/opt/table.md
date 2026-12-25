`buster-wf-opt -O2`, head `c5c9b3f4d` over its base `6c0e48538` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3bdb383a669679de`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0037 | 1.0064 (first 1.0100) | 0.9976 | 1.0031 | 1.0006 | 1.0031 | 1.0041 | 1.0062 | **1.0031** | 1.0064 | 1.0006 | 0.97% |
| shell | 1.0035 | 1.0075 | 0.9989 | 1.0025 | 1.0029 | 1.0033 | 1.0022 | 1.0039 | **1.0031** | 1.0075 | 1.0010 | 0.77% |

Timed again with twice the copies:

| cell | ratio | main again | main copies' spread |
| --- | --- | --- | --- |
| sqlite3 at p528 | 1.0064 | 1.0000 | 0.42% |

Within the 1% gate: the slowest placement reads 1.0075.
