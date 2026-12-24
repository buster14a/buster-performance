`buster-wf-cc`, head `a9d16d5a9` over its base `1b28bb59b` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `77533d8283a4e7bb`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0025 | 1.0002 | 0.9997 | 0.9987 | 0.9999 | 1.0004 | 0.9985 | 0.9990 | **0.9999** | 1.0025 | 1.0004 | 0.58% |
| shell | 1.0070 | 0.9998 | 1.0005 | 0.9999 | 1.0010 | 1.0013 | 1.0017 | 1.0015 | **1.0016** | 1.0070 | 1.0005 | 0.68% |

Within the 1% gate: the slowest placement reads 1.0070.
