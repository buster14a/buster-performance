`buster-wf-opt -O2`, head `9153674b1` over its base `717997137` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `e8031abb4a0ca9c3`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9995 | 0.9986 | 0.9993 | 1.0011 | 0.9990 | 0.9991 | 0.9965 | 1.0013 | **0.9993** | 1.0013 | 1.0006 | 0.62% |
| shell | 1.0007 | 1.0012 | 1.0019 | 1.0021 | 1.0010 | 0.9972 | 0.9955 | 0.9982 | **0.9997** | 1.0021 | 1.0006 | 0.51% |

Within the 1% gate: the slowest placement reads 1.0021.
