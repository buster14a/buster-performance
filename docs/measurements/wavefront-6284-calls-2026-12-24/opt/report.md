`buster-wf-opt -O2`, head `bcc76e502` over its base `6ffb083ca` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e05e2cc0fdbba3e6`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0034 | 1.0052 | 1.0015 | 1.0009 | 1.0014 | 1.0009 | 1.0010 | 1.0051 | **1.0024** | 1.0052 | 1.0009 | 0.77% |
| shell | 1.0006 | 0.9999 | 1.0038 | 0.9999 | 0.9957 | 0.9989 | 1.0017 | 1.0036 | **1.0005** | 1.0038 | 1.0005 | 0.60% |

Within the 1% gate: the slowest placement reads 1.0052.
