`buster-wf-cc`, head `d99868237` over its base `ce8d26ea8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `23825b4e1477ac29`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0008 | 1.0010 | 0.9979 | 1.0019 | 0.9987 | 1.0002 | 1.0015 | 1.0098 | **1.0015** | 1.0098 | 1.0004 | 0.35% |
| shell | 0.9982 | 1.0012 | 1.0008 | 1.0008 | 0.9986 | 1.0008 | 0.9980 | 1.0037 | **1.0003** | 1.0037 | 1.0007 | 1.71% |
| raddbg | 0.9981 | 1.0008 | 1.0008 | 1.0042 | 1.0028 | 1.0019 | 1.0014 | 1.0042 | **1.0018** | 1.0042 | 0.9986 | 1.17% |

Within the 1% gate: the slowest placement reads 1.0098.
